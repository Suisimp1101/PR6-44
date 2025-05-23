#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <openssl/evp.h>

#include "main.h"
#include "util.h"
#include "liaison.h"
#include "enchere.h"
#include "thread.h"
#include "parser.h"
#include "key.h"
#include "consensus.h"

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
struct peer_info_list *peer_list = NULL;    // liste des infos des autres pairs dans l'enchère (on l'initialise vide)
struct enchere_list *enchere_list = NULL;   // liste des enchères en cours dans le système
u_int16_t cpt = 0; // compteur d'enchères initiées

struct sockaddr_in6 self_ip; // le sockaddr_in6 de notre server tcp (= adresse perso)

volatile int sig = 1; // signale si le thread doit continuer de tourner

struct in6_addr adresse_encheres;
u_int16_t port_encheres;

/**
 * Thread représentant le serveur tcp d'un pair
 * args : sock_tcp_server déjà initialisé
 */
void *server_tcp_thread(void *args)
{
    int sock_tcp_server = *((int *)args);
    while(sig)
    {
        int sock_new_peer = accept(sock_tcp_server, NULL, NULL);
        if(sock_new_peer < 0)
        {
            perror("server_tcp_thread:accept");
            continue;
        }
        
        struct message code5_6 = recv_message(sock_new_peer, 5, NULL, NULL); // la taille du message de code 5 est égale à celle du message de code 6
        if(code5_6.CODE == 5)
        {
            struct message code50_51 = send_code50_51(&code5_6, peer_list, id); // on récupère le msg de code 50 ou 51 en fonction de code5
            send_message(sock_new_peer, code50_51, NULL);

            struct message code6 = get_message(6, code5_6.ID, 0, 0, NULL, NULL, &(code5_6.IP), code5_6.PORT, code5_6.CLE, 0, 0, 0);
            int size = send_to_list(code6, peer_list); // on envoie un message de code 6 à tous les pairs faisant partie du système d'enchères (pour ajouter le pair dans leur liste)
            if(size > 0)
                printf("server_tcp_thread:send_to_list: %i / %i messages envoyés\n", nb_peer-size-1, nb_peer-1);
            int sent = send_code7(sock_new_peer, id, adresse_encheres, port_encheres, nb_peer, self_ip.sin6_addr, self_ip.sin6_port, pubkey_str, peer_list);
            if (sent < 0) printf("Erreur d'envoi du code 7");
            send_code81(sock_new_peer, enchere_list);
        }
        shutdown(sock_new_peer, SHUT_RDWR);
        close(sock_new_peer);
        peer_list = add_peer_info(peer_list, get_peer_info_from_msg(code5_6)); // on ajoute le nouveau pair dans notre liste (qu'on reçoive un code 5 ou 6)
        nb_peer++; // on augmente le nombre de pairs actuellement dans le système
    }
    shutdown(sock_tcp_server, SHUT_RDWR);
    close(sock_tcp_server);
    return NULL;
}

/**
 * Thread lisant en continu sur l'adresse liaison
 */
void *listening_on_liaison_thread(void *args)
{
    int reading_sock = join_group(ADRESSE_LIAISON, PORT_LIAISON);
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);

    while(sig)
    {
        struct sockaddr_in6 new_peer;
        memset(&new_peer, 0, sizeof(new_peer));
        socklen_t new_peer_length = sizeof(new_peer);
        struct message code3 = recv_message(reading_sock, 3, &new_peer, &new_peer_length);
        if(code3.CODE != 3)
            continue;
        struct message code4 = get_message(4, id, 0, 0, NULL, NULL, &self_ip.sin6_addr, self_ip.sin6_port, NULL, 0, 0, 0);
        send_message(sock_udp_send, code4, &new_peer);
    }

    close(sock_udp_send);
    close(reading_sock);
    return NULL;
}

/**
 * Thread lisant en continu sur l'adresse enchère
 */
void *listening_on_auction_thread(void *args)
{
    int reading_sock = join_group_in6addr(adresse_encheres, port_encheres);
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);
    size_t slen;
    unsigned char *signature;

    while(sig)
    {
        struct sockaddr_in6 peer;
        memset(&peer, 0, sizeof(peer));

        char *message = malloc(1);
        ssize_t n = recv(reading_sock, message, 1, 0);
        if (n < 0) { perror("recv"); break; }
        u_int8_t i = *(u_int8_t *)message; //TODO : A verifier
        message = realloc(message, sizeof_buffer(i));
        n = recv(reading_sock, message+1, sizeof_buffer(i)-1, 0);
        message[n] = '\0';
        if (n < 0) { perror("recv"); break; }

        if (i==2){
            int valide = read_consensus(reading_sock , peer_list , message); //Considère qu'il est valide ou non
        }else if(i==10 || i==12 || i==13 || i==16 || i==18){
            u_int8_t lmess = sizeof(message); 
            sign(pkey, message, strlen(message), &signature, &slen);
            struct message code1 = get_message(1, id, lmess, slen, message, (char *)signature, &self_ip.sin6_addr, self_ip.sin6_port, NULL, 0, 0, 0);
            send_message(sock_udp_send, code1, &peer);
        }
        struct message rec_message = buf_to_message(message);
        //TODO : prendre les codes 8, 9, 10, 11 avec un if cas par cas
        switch(rec_message.CODE){
            case 8:      //cas: code 8
                struct enchere enchere = get_auction(rec_message.ID, rec_message.ID, rec_message.NUMV, rec_message.PRIX);
                recv_code8(id, enchere_list, enchere);
                break;
                
            case 9:     //cas: code 9
                u_int16_t ID_superviseur = get_ID_superviseur(enchere_list, rec_message.NUMV);
                struct enchere enchere_p = get_auction(rec_message.ID, ID_superviseur, rec_message.NUMV, rec_message.PRIX);
                recv_code9(id, enchere_list, enchere_p, sock_udp_send, adresse_encheres, port_encheres);
                break;
            
            case 10:    //cas: code 10
                u_int16_t ID_superviseur = get_ID_superviseur(enchere_list, rec_message.NUMV);
                struct enchere enchere = get_auction(rec_message.ID, ID_superviseur, rec_message.NUMV, rec_message.PRIX);
                recv_code10(enchere_list, enchere);
                break;
            case 15:    //cas: code 15
                recv_code15(rec_message.ID, rec_message.NUMV);
                break;
        }
    }

    close(sock_udp_send);
    close(reading_sock);
    return NULL;

    //Free mallocs etc
}

void *listening_on_validations_thread(void *args)
{
    int sock_udp = *((int *)args); 
    int validations = 0;
    struct peer_sign_list *list;
    size_t slen;
    unsigned char *signature;
    int i = 0;
    struct message code1;
    while(i<nb_peer-1){
        int ret = read_select(sock_udp, T1);
        if (ret == -1)
            perror("listening_on_validations_thread:select"); // en cas d'erreur on renvoie une demande
        else if (ret > 0)
        {
            code1 = recv_message(sock_udp, 1, NULL, NULL); //TODO : étape F
            if(code1.CODE != 1 || code1.ID == id)
                continue; 
            if(verify(key_to_evp(code1.CLE), code1.MESS, code1.LMESS, code1.SIG, code1.LSIG)==1){
                struct peer_sign info = get_peer_sign_from_msg(code1);
                list = add_peer_sign(list, info);
                validations++;
            }
        }
        i++;
    }

    sign(pkey, code1.MESS, strlen(code1.MESS), &signature, &slen);
    send_code2(sock_udp, id, code1.MESS, slen, signature, self_ip, validations, list);

    close(sock_udp);
    return NULL;
}

int main()
{
    generate_ed25519_key("public-key.pem", "private-key.pem"); //On génète une pair de clé publique/privée
	pkey = convert_private_key_to_evp_pkey("private-key.pem") ; //Clé privée
    pubkey = convert_public_key_to_evp_pkey("public-key.pem") ; //Clé publique
    get_public_key_str(pubkey_str);

    int server_tcp = init_tcp_server(0); // on le close dans son thread
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);
    self_ip = init_self_ip(server_tcp);
    // print_peerinfo(get_peer_info(0, self_ip.sin6_addr, self_ip.sin6_port, NULL)); // DEBUG affiche sa propre ip

    pthread_t serv_tcp = init_server_tcp_thread(&server_tcp);
    join_auction(self_ip, &id, &nb_peer, &peer_list, &adresse_encheres, &port_encheres, pubkey_str, &enchere_list);
    pthread_t read_liaison = init_listening_on_liaison_thread();
    pthread_t read_consensus = init_listening_on_auction_thread();

    //gestion d'entrées d'utilisateur
    while(sig){
        char bufferInput[100];
        show_commands();
        fgets(bufferInput, 100, stdin);
        int res_input = parse_input(bufferInput);   //résultat du contenu du parser
        treat_parse(res_input, sock_udp_send, id, &cpt, &enchere_list, adresse_encheres, port_encheres);
    }
    
    //---------------DEBUG---------------//
    // permet d'afficher quand on peut rejoindre le système d'enchères, puis affiche tous les pairs enregistrés toutes les 5 secondes
    printf("c'est bon\n");
    // tous les while(sig) ne sont pour le moment pas fonctionnel
    // TODO : mettre en place un système qui met sig = 0, qui libère les ressources et arrête le programme

    //---------------DEBUG---------------//
    // TODO : gérer le signal SIGINT pour qu'il exécute le code suivant et faire en sorte que les threads se stoppent
    // TODO : SIGINT nous fait quitter toutes les listes

    //exit :
        sig = 0;
        pthread_join(serv_tcp, NULL);
        pthread_join(read_liaison, NULL);
        pthread_join(read_consensus, NULL);
        free_list(peer_list);
        return 0;
}

