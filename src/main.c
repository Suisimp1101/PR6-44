#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <openssl/evp.h>
#include <openssl/ssl.h>

#include "main.h"
#include "util.h"
#include "liaison.h"
#include "enchere.h"
#include "thread.h"
#include "parser.h"
#include "key.h"
#include "consensus.h"
#include "tls_communication.h"

#include "message.h"
#include "peer_info.h"
#include "peer_sign.h"
#include "struct_enchere.h"

#include "debug.h"

int id = 1;                 // id du pair
int nb_peer = 1;            // nombre de pairs dans le groupe d'enchères
EVP_PKEY *pkey = NULL;          // clé privée
EVP_PKEY *pubkey = NULL;        // clé publique
char pubkey_str[113];
size_t len = 0;
struct peer_info_list *peer_list = NULL;    // liste des infos des autres pairs dans l'enchère (on l'initialise vide)
struct enchere_list *enchere_list = NULL;   // liste des enchères en cours dans le système
u_int16_t cpt = 0; // compteur d'enchères initiées

struct sockaddr_in6 self_ip; // le sockaddr_in6 de notre server tcp (= adresse perso)

pthread_mutex_t lock1 = PTHREAD_MUTEX_INITIALIZER; //Mutex pour le consensus chez chaque pair
pthread_mutex_t lock2 = PTHREAD_MUTEX_INITIALIZER; //Mutex pour le consensus chez le suerviseur
pthread_mutex_t lock_peer_list = PTHREAD_MUTEX_INITIALIZER; // Mutex pour les accès à la liste peer_list
pthread_mutex_t lock_enchere_list = PTHREAD_MUTEX_INITIALIZER; // Mutex pour les accès à la liste enchere_list
pthread_mutex_t lock_sig = PTHREAD_MUTEX_INITIALIZER; // Mutex pour les accès à sig
pthread_mutex_t lock_consensus = PTHREAD_MUTEX_INITIALIZER; // Mutex pour les accès à consensus

volatile int sig = 1; // signale si le thread doit continuer de tourner
volatile int consensus = 0; //indique si le superviseur est en phase de consensus(1) ou non(0)

struct in6_addr adresse_encheres;
u_int16_t port_encheres;

/**
 * @returns sig de façon thread-safe
 */
int access_to_sig()
{
    int x = 0;
    pthread_mutex_lock(&lock_sig);
    x = sig;
    pthread_mutex_unlock(&lock_sig);
    return x;
}

/**
 * @returns consensus de façon thread-safe
 */
int access_to_consensus()
{
    int x = 0;
    pthread_mutex_lock(&lock_consensus);
    x = consensus;
    pthread_mutex_unlock(&lock_consensus);
    return x;
}

/**
 * modifie consensus de façon thread-safe
 */
void modify_consensus(int x)
{
    pthread_mutex_lock(&lock_consensus);
    consensus = x;
    pthread_mutex_unlock(&lock_consensus);
}

/**
 * Thread représentant le serveur tcp d'un pair
 * args : sock_tcp_server déjà initialisé
 */
void *server_tcp_thread(void *args)
{
    int sock_tcp_server = *((int *)args);
    int ret = 0;
    while(access_to_sig())
    {
        while(ret <= 0 && access_to_sig())
            ret = read_select(sock_tcp_server, T4);
        if(!access_to_sig()) break;

        int sock_new_peer = accept(sock_tcp_server, NULL, NULL);
        if(sock_new_peer < 0) 
        {
            perror("server_tcp_thread:accept");
            ret = 0;
            continue;
        }

        SSL_CTX *ctx;
        SSL *ssl = init_server_TLS(sock_new_peer, &ctx);
        
        struct message code5_6 = recv_message_TLS(ssl, 5); // la taille du message de code 5 est égale à celle du message de code 6
        if(code5_6.CODE == 5)
        {
            pthread_mutex_lock(&lock_peer_list);
            struct message code50_51 = get_code50_51(&code5_6, peer_list, id); // on récupère le msg de code 50 ou 51 en fonction de code5
            send_message_TLS(ssl, code50_51);

            struct message code6 = get_message(6, code5_6.ID, 0, 0, NULL, NULL, &(code5_6.IP), code5_6.PORT, code5_6.CLE, 0, 0, 0);
            int size = send_to_list(code6, peer_list); // on envoie un message de code 6 à tous les pairs faisant partie du système d'enchères (pour ajouter le pair dans leur liste)
            if(size > 0)
                printf("server_tcp_thread:send_to_list: %i / %i messages envoyés\n", nb_peer-size-1, nb_peer-1);

            int sent = send_code7(ssl, id, adresse_encheres, port_encheres, nb_peer, self_ip.sin6_addr, self_ip.sin6_port, pubkey_str, peer_list);
            if (sent < 0) printf("Erreur d'envoi du code 7");
            pthread_mutex_unlock(&lock_peer_list);

            pthread_mutex_lock(&lock_enchere_list);
            send_code81(ssl, enchere_list);
            pthread_mutex_unlock(&lock_enchere_list);
        }
        free_TLS(sock_new_peer, ssl, ctx);
        pthread_mutex_lock(&lock_peer_list);
        peer_list = add_peer_info(peer_list, get_peer_info_from_msg(code5_6)); // on ajoute le nouveau pair dans notre liste (qu'on reçoive un code 5 ou 6)
        nb_peer++; // on augmente le nombre de pairs actuellement dans le système
        pthread_mutex_unlock(&lock_peer_list);
    }
    shutdown(sock_tcp_server, SHUT_RDWR);
    close(sock_tcp_server);
    return NULL;
}

/**
 * Thread lisant en continu sur l'adresse liaison
 */
void *listening_on_liaison_thread()
{
    int reading_sock = join_group(ADRESSE_LIAISON, PORT_LIAISON);
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);
    int ret = 0;

    while(access_to_sig())
    {
        while(ret <= 0 && access_to_sig())
            ret = read_select(reading_sock, T4);
        if(!access_to_sig()) break;
        struct sockaddr_in6 new_peer;
        memset(&new_peer, 0, sizeof(new_peer));
        socklen_t new_peer_length = sizeof(new_peer);
        struct message code3 = recv_message(reading_sock, 3, &new_peer, &new_peer_length);
        if(code3.CODE != 3)
        {
            ret = 0;
            continue;
        }
        struct message code4 = get_message(4, id, 0, 0, NULL, NULL, &self_ip.sin6_addr, self_ip.sin6_port, NULL, 0, 0, 0);
        send_message(sock_udp_send, code4, &new_peer);
        ret = 0;
    }

    close(sock_udp_send);
    close(reading_sock);
    return NULL;
}

/**
 * Thread lisant en continu sur l'adresse enchère
 */
void *listening_on_auction_thread()
{
    int reading_sock = join_group_in6addr(adresse_encheres, port_encheres);
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);
    int ret = 0;

    while(access_to_sig())
    {
        while(ret <= 0 && access_to_sig())
            ret = read_select(reading_sock, T4);
        if(!access_to_sig()) break;

        struct sockaddr_in6 peer;
        memset(&peer, 0, sizeof(peer));

        size_t le = get_max_size() + sizeof_peersign() * 3;
        char *message = malloc(le);
        memset(message, 0, le);
        u_int8_t i = get_code_unknown_message(message,le, reading_sock, &peer);
        struct message msg = buf_to_message(message);

        if (i==2){
            pthread_mutex_unlock(&lock1);
            pthread_mutex_lock(&lock_peer_list);
            if(read_consensus(reading_sock, id, peer_list, message, len, pubkey_str, nb_peer)==1){
                pthread_mutex_lock(&lock_enchere_list);
                validated_message(message,&enchere_list,&peer_list);
                pthread_mutex_unlock(&lock_enchere_list);
            } 
            pthread_mutex_unlock(&lock_peer_list);

        }else if(i==10 || i==12 || i==13 || i==16 || i==18){
            pthread_mutex_lock(&lock1);
            sign_send_message(pkey,message,sizeof_buffer(msg.CODE),sock_udp_send,id,peer);
        }
        u_int16_t ID_superviseur;
        struct enchere enchere;
        switch(msg.CODE){
            case 8:      //cas: code 8
                enchere = get_auction(msg.ID, msg.ID, msg.NUMV, msg.PRIX);
                recv_code8(id, &enchere_list, enchere);
                break;
                
            case 9:     //cas: code 9
                ID_superviseur = get_ID_superviseur(enchere_list, msg.NUMV);
                enchere = get_auction(msg.ID, ID_superviseur, msg.NUMV, msg.PRIX);
                recv_code9(id, enchere_list, enchere, sock_udp_send, adresse_encheres, port_encheres, access_to_consensus());
                break;

            case 11:    //cas: code 11
                printf("La vente %d de l'utilisateur %d va bientôt terminer : le prix est à %d$\n",msg.NUMV,msg.ID,msg.PRIX);
                break;

            case 13:
                if(id == msg.ID)
                    init_listening_on_validations_thread(&sock_udp_send);
                break;

            case 14:    //cas: code 14
                recv_code14(msg.ID, msg.NUMV);
                break;

            case 15:    //cas: code 15
                recv_code15(msg.ID, msg.NUMV);
                break;

            case 16:    //cas: code 16
                // recv_code16(msg.ID, msg.NUMV); // code erroné, non fini car erreur dans le sujet
                break;

            case 17:    //cas: code 17
                // recv_code17(msg.ID, msg.NUMV); // implémentation incomplète
                break;
        }
        free(message);
        ret = 0;
    }

    close(sock_udp_send);
    close(reading_sock);
    return NULL;
}

void *listening_on_validations_thread(void *args)
{
    modify_consensus(1);
    int sock_udp = *((int *)args);
    int validations = 0;
    struct peer_sign_list *list = NULL;
    size_t slen = 0;
    unsigned char *signature = NULL;
    int i = 0;
    struct message code1;
    memset(&code1, 0, sizeof(code1));
    pthread_mutex_lock(&lock2);
    while(i<nb_peer){
        int ret = read_select(sock_udp, T1);
        if (ret == -1)
            perror("listening_on_validations_thread:select"); // en cas d'erreur on renvoie une demande
        else if (ret > 0)
        {
            code1 = recv_message(sock_udp, 1, NULL, NULL); 
            if(code1.CODE == 9 ){  
                struct sockaddr_in6 adrsend = get_group_address_in6addr(adresse_encheres, port_encheres);
                struct message code14 = get_code14(code1.ID, code1.NUMV, code1.PRIX);
                send_message(sock_udp, code14, &adrsend);
            }
            if(code1.ID == id){
                i++;
                continue;
            }
            pthread_mutex_lock(&lock_peer_list);
            struct peer_info *peer = peerinfo_by_id(peer_list, code1.ID);
            pthread_mutex_unlock(&lock_peer_list);
            if(verify(key_to_evp(peer->CLE,len), code1.MESS, code1.LMESS, code1.SIG, code1.LSIG)==1){
                struct peer_sign info = get_peer_sign_from_msg(code1);
                list = add_peer_sign(list, info);
                validations++;
            }
        }
        i++;
    }
    pthread_mutex_unlock(&lock2);

    sign(pkey, code1.MESS, code1.LMESS, &signature, &slen);
    send_code2(sock_udp, id, code1.MESS, code1.LMESS, slen, signature, validations, list,adresse_encheres,port_encheres);

    modify_consensus(0);
    close(sock_udp);
    free_sign_list(list);
    return NULL;
}

void *wait_T3_thread(void *args){
    ThreadArgs* arguments = (ThreadArgs*)args;
    int sock = socket(PF_INET6, SOCK_DGRAM, 0);
    u_int32_t numv = arguments->numv;
    u_int32_t prix = arguments->prix;
    atomic_int *stop = arguments->stop;
    u_int16_t idgagnant = arguments->id;
    u_int16_t idsuper = arguments->idsuper;
    for(int j=0;j<2;j++){
        for(int i=0; i < T3 ; i++){
            if(atomic_load(stop)==1) {
                i=0;
                j=0;
            }else if(atomic_load(stop)==1){
                close(sock);
                return NULL;
            }
            sleep(1);
        }
        struct sockaddr_in6 tmp = get_group_address_in6addr(adresse_encheres,port_encheres);
        if(j==0){
            struct message code11 = get_message(11,idsuper,0,0,NULL,NULL,NULL,0,0,numv,prix,0);
            int sent = send_message(sock, code11, &tmp); // on envoie le tout
            if(sent<0){
                close(sock);
                perror("wait_T3_thread:send");
            }
        }else{
            struct message code12 = get_message(12,idgagnant,0,0,NULL,NULL,NULL,0,0,numv,prix,0);
            pthread_t read_validations = init_listening_on_validations_thread(&sock);
            int sent = send_message(sock, code12, &tmp); // on envoie le tout
            if(sent<0){
                close(sock);
                perror("wait_T3_thread:send");
            }
            pthread_join(read_validations, NULL);
        close(sock);
        return NULL;
        }
    }
    return NULL;
}

int main()
{
    if(init_main(&pkey, &pubkey, pubkey_str, &self_ip, &len))
        return 1;

    int server_tcp = init_tcp_server(PORT_PERSO); // on le close dans son thread
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);
    // print_peerinfo(get_peer_info(id, self_ip.sin6_addr, self_ip.sin6_port, pubkey_str)); // DEBUG affiche sa propre ip /////////////////////

    pthread_t serv_tcp = init_server_tcp_thread(&server_tcp);
    join_auction(self_ip, &id, &nb_peer, &peer_list, &adresse_encheres, &port_encheres, pubkey_str, &enchere_list);
    pthread_t read_liaison = init_listening_on_liaison_thread();
    pthread_t read_consensus = init_listening_on_auction_thread();
    //gestion d'entrées d'utilisateur
    while(access_to_sig()){
        char bufferInput[100];
        show_commands();
        fgets(bufferInput, 100, stdin);
        int res_input = parse_input(bufferInput);   //résultat du contenu du parser
        treat_parse(res_input, sock_udp_send, id, &cpt, &enchere_list, adresse_encheres, port_encheres, &sig, pkey, &lock_sig);
    }

    printf("Vous quittez l'enchère.\n");

    pthread_join(serv_tcp, NULL);
    printf("SERVEUR TCP FERME CORRECTEMENT\n");

    pthread_join(read_liaison, NULL);
    printf("READ LIAISON FERME CORRECTEMENT\n");

    pthread_join(read_consensus, NULL);
    printf("SERVEUR ENCHERE FERME CORRECTEMENT\n");

    free_list(peer_list);
    free_enchere_list(enchere_list);
    free(INTERFACE_LOCALE);
    EVP_PKEY_free(pkey);
    EVP_PKEY_free(pubkey);
    return 0;
}
