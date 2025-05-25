#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <openssl/ssl.h>
#include <openssl/evp.h>

#include "consensus.h"
#include "key.h"
#include "struct_enchere.h"
#include "enchere.h"
#include "message.h"
#include "peer_info.h"
#include "util.h"
#include "liaison.h"
#include "thread.h"
#include "tls_communication.h"

/*******************************************************enchere*******************************************************/

/**
 * crée une enchère et l'ajoute à la liste d'enchère
 * @returns la taille envoyée dans le send (du code 8) à l'adresse enchère
 */
int start_auction(int sock_udp_send, u_int16_t id, u_int16_t *cpt, u_int32_t prix, struct enchere_list **list, struct in6_addr adresse, u_int16_t port)
{
    struct sockaddr_in6 adrsend = get_group_address_in6addr(adresse, port); 
    *cpt += 1;
    u_int32_t numv = get_numv(id, *cpt);

    struct enchere new_enchere = get_auction(id, id, numv, prix);
    ThreadArgs* args = malloc(sizeof(ThreadArgs));
    if (!args) {
        perror("malloc");
    }
    args->numv = new_enchere.NUMV;
    args->prix = new_enchere.PRIX;
    args->stop = new_enchere.STOP;
    args->idsuper = new_enchere.ID_superviseur; 
    args->id = new_enchere.ID;
    new_enchere.thread = init_wait_T3_thread(args); 
    struct message code8 = get_code8(new_enchere);
    *list = add_enchere(*list, new_enchere);
    printf("-------------------------------\n");
    printf("Une nouvelle enchère a été ajoutée !\n");
    printf("Numéro de l'enchère : %i\n", numv);
    printf("-------------------------------\n");
    return send_message(sock_udp_send, code8, &adrsend);
}

/**
 * permet de surrenchérir (envoie un message de code9)
 * @returns la taille du buffer envoyé
 */
int outbid(int sock_udp_send, u_int16_t id, u_int32_t numv, u_int32_t prix, struct in6_addr adresse, u_int16_t port){
    struct sockaddr_in6 adrsend = get_group_address_in6addr(adresse, port);
    struct message code9 = get_code9(id, numv, prix);
    return send_message(sock_udp_send, code9, &adrsend);
}

int select_code10(int sock_udp_send, struct enchere_list **list, u_int16_t id, u_int32_t numv, u_int32_t prix, struct in6_addr adresse, u_int16_t port, EVP_PKEY *pkey)
{
    struct sockaddr_in6 adrsend = get_group_address_in6addr(adresse, port);
    struct message code9 = get_code9(id, numv, prix);
    int sock_read_auction = join_group_in6addr(adresse, port);
    int select;
    int sent;
    for(int i = 0; i < 2; i++)
    {
        select = read_select(sock_read_auction, T1);
        if(select == -1) return -1;
        if(select == 0)
            sent = send_message(sock_udp_send, code9, &adrsend);
        else 
        {
            struct sockaddr_in6 peer;
            memset(&peer, 0, sizeof(peer));
            socklen_t size = sizeof(peer);
            char *buf_of_msg = malloc(get_max_size());
            memset(buf_of_msg, 0, get_max_size());
            recvfrom(sock_read_auction, buf_of_msg, sizeof_buffer(10), 0, (struct sockaddr *)&peer, &size);
            int code = *((u_int8_t *) buf_of_msg);
            if(code == 10) {
                sign_send_message(pkey, buf_of_msg, sizeof_buffer(code), sock_udp_send,id,peer);
                free(buf_of_msg);
                return 1;
            }
            free(buf_of_msg);
        }
    }
    // TODO : h) superviseur absent
    u_int16_t id_superviseur = get_ID_superviseur(list, numv);
    struct message code16 = get_code16(id_superviseur, numv);
    send_message(sock_udp_send, code16, &adrsend);
    //TODO : faire un consensus pour le code 16 et trouver COMMENT COMPARER ID DE P ET ID DE Q QUAND ON A UNIQUEMENT LES MESSAGES SACHANT QUE ID = ID DU SUPERVISEUR

    return 0;
}

/**
 * @returns le message de code 8 en fonction d'un struct enchère
 */
struct message get_code8(struct enchere enchere)
{
    return get_message(8, enchere.ID, 0, 0, NULL, NULL, NULL , 0 , NULL, enchere.NUMV, enchere.PRIX, 0);
}

/**
 * ajoute l'enchère à la liste à la réception du code 8
 */
void recv_code8(u_int16_t id, struct enchere_list **list, struct enchere enchere)  //ajoute enchere dans la liste lorsqu'un code 8 est reçu
{
    if(id != enchere.ID_superviseur)
        *list = add_enchere(*list, enchere);
}

/**
 * @returns le message de code 9 en fonction d'un id, numv et d'un prix
 */
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(9, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}

/**
 * destinée au superviseur, vérifie que le prix de la surrenchère soit supérieure à celle actuelle
 * si elle l'est, envoie un message de code 10  (accepte)
 * sinon envoie un message de code 15 (refuse)
 */
void recv_code9(u_int16_t id, struct enchere_list *list, struct enchere enchere, int sock_udp_send, struct in6_addr adresse, u_int16_t port, volatile int consensus)
{   
    printf("recv\n");
    printf("-------------------------------\n");
    printf("Proposition de surrenchère envoyée !\n");
    printf("ID du surrenchérisseur: %i\n", enchere.ID);
    printf("Numéro de l'enchère : %i\n", enchere.NUMV);
    printf("Nouveau prix proposé: %i\n", enchere.PRIX);
    printf("-------------------------------\n");
    if(enchere.ID_superviseur == id){       //vérifie si le réceptionneur est bien le superviseur de l'enchère
        struct enchere *enchere_s = search_enchere(list, enchere.NUMV);
        struct sockaddr_in6 adrsend = get_group_address_in6addr(adresse, port); 
        if(consensus == 1){
            struct message code14 = get_code14(enchere.ID, enchere.NUMV, enchere.PRIX);
            send_message(sock_udp_send, code14, &adrsend);
        }
        else if(enchere_s->PRIX < enchere.PRIX){     
            struct message code10 = get_code10(enchere.ID, enchere.NUMV, enchere.PRIX);
            send_message(sock_udp_send, code10, &adrsend);
        }else{
            struct message code15 = get_code15(enchere.ID, enchere.NUMV, enchere.PRIX);
            send_message(sock_udp_send, code15, &adrsend);
        }
    }
}

/**
 * @returns le message de code 10 en fonction de l'id, numv et prix de la surrenchère
 */
struct message get_code10(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(10, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}


//TODO: code pour recv_code10 
void recv_code10(struct enchere_list **list, struct enchere enchere)
{
    ThreadArgs* args = malloc(sizeof(ThreadArgs));
    if (!args) {
        perror("malloc");
    }
    args->numv = enchere.NUMV;
    args->prix = enchere.PRIX;
    args->stop = enchere.STOP;
    args->idsuper = enchere.ID_superviseur; 
    args->id = enchere.ID;
    //TODO: attendre le consensus (appel du thread -> va voir dans le groupe) puis exécuter la suite si le consensus est validé
    *list = update_enchere(*list, enchere); //TODO : On les replacera
}

/**
 * envoie le message de code 13 (le pair veut quitter le système)
 */
int send_code13(int sock_udp, u_int16_t id, struct in6_addr adr, int port)
{
    struct sockaddr_in6 address = get_group_address_in6addr(adr, port);
    struct message code13 = get_message(13, id, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 0);
    return send_message(sock_udp, code13, &address);
}

/**
 * Action à effectuer lorsqu'on reçoit le code 13 (supprimer le pair de la liste)
 */
void recv_code13(u_int16_t id, struct peer_info_list **list)
{
    *list = remove_by_id(*list, id);
    printf("-------------------------------\n");
    printf("Le pair d'id %i a quitté l'enchère\n", id);
    printf("-------------------------------\n");
}

/**
 * @returns le message de code 14 en fonction de l'id, numv et prix de la surrenchère refusée en cas de concurrence
 */
struct message get_code14(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(14, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}

/**
 * affiche un message informant le refus d'une surrenchère
 */
void recv_code14(u_int16_t id, u_int32_t numv)
{
    printf("-------------------------------\n");
    printf("CODE 14\n");
    printf("La surrenchère de l'identifiant %i pour la vente %i a été refusée\n", id, numv);
    printf("Motif: en concurrence\n");
    printf("-------------------------------\n");
}

/**
 * @returns le message de code 15 en fonction de l'id, numv et prix de la surrenchère refusée en cas de prix trop bas
 */
struct message get_code15(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(15, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}

/**
 * affiche un message informant le refus d'une surrenchère
 */
void recv_code15(u_int16_t id, u_int32_t numv)
{
    printf("-------------------------------\n");
    printf("CODE 15\n");
    printf("La surrenchère de l'identifiant %i pour la vente %i a été refusée\n", id, numv);
    printf("Motif: Prix trop bas\n");
    printf("-------------------------------\n");
}

/**
 * @returns le message de code 16 en fonction de l'id du superviseur porté disparu et du numv de son enchère
 */
struct message get_code16(u_int16_t id, u_int32_t numv)
{
    return get_message(16, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, 0, 0);
}

/**
 * affiche un message informant la disparition d'un superviseur
 */
void recv_code16(u_int16_t id, u_int32_t numv)
{
    printf("-------------------------------\n");
    printf("CODE 16\n");
    printf("Le superviseur de l'enchère %i a disparu\n", numv);
    printf("ID du superviseur:%i\n", id);
    printf("-------------------------------\n");
}

/**
 * message envoyé par un pair P ayant un ID plus grand qu'un pair Q lorsque tous les deux ont envoyé un même code 16
 * @returns le message de code 17 en fonction de l'id du superviseur porté disparu et du numv de son enchère qui sera envoyé 
 */
struct message get_code17(u_int16_t id, u_int32_t numv)
{
    return get_message(17, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, 0, 0);
}

/**
 * affiche un message informant la disparition d'un superviseur
 */
void recv_code17(u_int16_t id, u_int32_t numv)
{
    printf("-------------------------------\n");
    printf("CODE 17\n");
    printf("Le superviseur de l'enchère %i a disparu\n", numv);
    printf("ID du superviseur:%i\n", id);
    printf("-------------------------------\n");
}

/**
 * @returns le message de code 18 en fonction de l'id de l'expéditeur et du nombre de pairs disparus 
 */
struct message get_code18(u_int16_t id, u_int16_t nb)
{
    return get_message(18, id, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, nb);
}


/**
 * affiche un message informant la disparition de pairs
 */
void recv_code_18(u_int16_t id, u_int16_t nb)
{
    printf("-------------------------------\n");
    printf("CODE 18\n");
    printf("Message de l'identifiant %i : des pairs ont disparu \n", id);
    printf("Nombre de pairs disparus:%i\n", nb);
    printf("-------------------------------\n");
}

/**
 * envoie le code81 (= envoie la liste des enchères déjà initiées)
 * 
 * @returns le nombre d'octets envoyés
 */
int send_code81(SSL *ssl, struct enchere_list *enchere_list)
{
    size_t length = sizeof_enchere_list(enchere_list);
    struct message code81 = get_message(81, 0, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, (u_int32_t)length / sizeof_enchere());
    length += sizeof_buffer(81);
    char *buffer = malloc(length); // on alloue l'espace nécessaire (code81 + list)
    memset(buffer, 0, length);
    int size = message_to_buf(code81, buffer); // on copie le message dans le buffer
    size += enchere_list_to_buf(enchere_list, buffer+size); // on copie la liste dans le buffer
    int sent = SSL_write(ssl, buffer, size); // on envoie le tout
    free(buffer);
    return sent;
}

/**
 * permet de récupérer la liste des enchères en cours dans le système
 */
void recv_code81(SSL *ssl, struct enchere_list **list)
{
    struct message code81 = recv_message_TLS(ssl, 81);
    *list = recv_enchere_list(ssl, code81.NB);
}
