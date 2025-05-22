#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "struct_enchere.h"
#include "enchere.h"
#include "message.h"
#include "peer_info.h"
#include "util.h"
#include "liaison.h"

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
    struct message code8 = get_code8(new_enchere);
    *list = add_enchere(*list, new_enchere);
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

//TODO: code pour recv_code10  

/**
 * @returns le message de code 8 en fonction d'un struct enchère
 */
struct message get_code8(struct enchere enchere)
{
    return get_message(8, enchere.ID, 0, 0, NULL, NULL, NULL , 0 , NULL, enchere.NUMV, enchere.PRIX, 0);
}

void recv_code8(struct enchere_list *list, struct enchere enchere)  //ajoute enchere dans la liste lorsqu'un code 8 est reçu
{
    add_enchere(list, enchere);
}

/**
 * @returns le message de code 9 en fonction d'un id, numv et d'un prix
 */
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(9, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}


//TODO: code pour recv_code9 => ce qu il doit faire => il doit verif son ID puis le prix de la surrenchere

void recv_code9(u_int16_t id, struct enchere_list *list, struct enchere enchere)
{   
    //TODO: faire le code
}

//TODO : le déplacer pour le consensus
struct message get_code10(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(10, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}

//TODO: code pour recv_code10 
void recv_code10(struct enchere_list *list, struct enchere enchere)
{
    update_enchere(list, enchere);
}


/**
 * envoie le code81 (= envoie la liste des enchères déjà initiées)
 * 
 * @returns le nombre d'octets envoyés
 */
int send_code81(int socket, struct enchere_list *enchere_list)
{
    size_t length = sizeof_enchere_list(enchere_list) / sizeof_enchere();
    struct message code81 = get_message(81, 0, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, (u_int32_t)length);
    length += sizeof_buffer(81);
    char *buffer = malloc(length); // on alloue l'espace nécessaire (code81 + list)
    memset(buffer, 0, length);
    int size = message_to_buf(code81, buffer); // on copie le message dans le buffer
    size += enchere_list_to_buf(enchere_list, buffer+size); // on copie la liste dans le buffer
    int sent = send(socket, buffer, size, 0); // on envoie le tout
    free(buffer);
    return sent;
}

void recv_code81(int socket, struct enchere_list **list)
{
    struct message code81 = recv_message(socket, 81, NULL, NULL);
    *list = recv_enchere_list(socket, code81.NB);
}
