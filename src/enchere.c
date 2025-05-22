#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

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

/**
 * permet de récupérer un numv
 * @returns la concaténation de id et de cpt (en base 10)
 */
u_int32_t get_numv(u_int16_t id, u_int16_t cpt)
{
    unsigned current_value = 10;
    while(cpt >= current_value)
    {
        current_value *= 10;
    }
    return id * current_value + cpt;        
}

/**
 * @returns un struct enchère en fonction des paramètres
 */
struct enchere get_auction(u_int16_t id, u_int16_t id_s, u_int32_t numv, u_int32_t prix)
{
    struct enchere enchere;
    memset(&enchere, 0, sizeof(enchere));
    enchere.ID = id;
    enchere.ID_superviseur = id_s;
    enchere.NUMV = numv;
    enchere.PRIX = prix;
    return enchere;
}

size_t sizeof_enchere()
{
    struct enchere e;
    return sizeof(e.ID) + sizeof(e.NUMV) + sizeof(e.PRIX);
}

/**
 * Prend un struct enchere et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int enchere_to_buf(struct enchere auction, char *buffer)
{
    int index = 0;
    auction.ID = htons(auction.ID);
    memcpy(buffer, &(auction.ID), sizeof(auction.ID));
    index += sizeof(auction.ID);

    auction.NUMV = htonl(auction.NUMV);
    memcpy(buffer+index, &(auction.NUMV), sizeof(auction.NUMV));
    index += sizeof(auction.NUMV);

    auction.PRIX = htonl(auction.PRIX);
    memcpy(buffer+index, &(auction.PRIX), sizeof(auction.PRIX));
    index += sizeof(auction.PRIX);

    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct enchere
 * 
 * @returns le struct enchere
 */
struct enchere buf_to_enchere(char *buffer)
{
    struct enchere auction;
    memset(&auction, 0, sizeof(auction));

    int index = 0;
    memcpy(&(auction.ID), buffer + index, sizeof(auction.ID));
    auction.ID = ntohs(auction.ID);
    index += sizeof(auction.ID);

    memcpy(&(auction.NUMV), buffer+index, sizeof(auction.NUMV));
    auction.NUMV = ntohl(auction.NUMV);
    index += sizeof(auction.NUMV);

    memcpy(&(auction.PRIX), buffer+index, sizeof(auction.PRIX));
    auction.PRIX = ntohl(auction.PRIX);
    index += sizeof(auction.PRIX);

    return auction;
}

/**
 * permet d'afficher les données d'une enchère
 */
void print_enchere(struct enchere enchere){         //affiche l'enchère
    printf("-------------------------------\n");
    printf("Numéro de vente : %i\n", enchere.NUMV);
    printf("ID du dernier acheteur : %i\n", enchere.ID);
    printf("ID du superviseur : %i\n", enchere.ID_superviseur);
    printf("Prix : %i\n", enchere.PRIX);
    printf("-------------------------------\n");
}

/*******************************************************enchere_list*******************************************************/

/**
 * permet d'ajouter un élément à la list (liste d'enchères)
 * @returns un pointeur du premier élément de la liste
 */
struct enchere_list *add_enchere(struct enchere_list *list, struct enchere enchere)
{
    struct enchere_list *new_list = malloc(sizeof(struct enchere_list));
    memset(new_list, 0, sizeof(struct enchere_list));
    new_list->enchere = enchere;
    new_list->next = list;
    return new_list;
}

/**
 * permet de retirer un élément de la list (liste d'enchère)
 * @returns un pointeur du premier élément de la liste
 */
struct enchere_list *remove_enchere(struct enchere_list *list_enchere, u_int32_t numv)
{
    struct enchere_list *list = list_enchere;       //retire l'enchère avec le numéro de vente passé en paramètres de la liste d'enchères
    if(exists(list,numv)){
        if(list->enchere.NUMV == numv){
            return list->next;
        }
        while(list->next->enchere.NUMV != numv){
            list = list->next;
        }
        list->next = list->next->next;
    }
    return list_enchere;
}

struct enchere_list *update_enchere(struct enchere_list *list_enchere, struct enchere enchere)
{
    struct enchere_list *list = list_enchere;       //remplace l'enchère existante par la surrenchère si le prix de cette dernière est strictement supérieure
    if(exists(list_enchere, enchere.NUMV)){
        while(list_enchere->next != NULL){
            if(list_enchere->enchere.NUMV == enchere.NUMV){
                list->enchere = enchere;
            }else{
                list->enchere = list_enchere->enchere;
            }
        }
    }else{
        printf("L'enchère n'existe pas!\n");    //DEBUG
    }
    return list;
}

/**
 * permet d'afficher chaque enchère d'une liste
 */
void print_enchere_list(struct enchere_list *list)  //affiche la liste d'enchères
{
    if(list == NULL)
        printf("LISTE VIDE\n");
    while(list != NULL)
    {
        print_enchere(list->enchere);
        list = list->next;
    }
}

/**
 * @returns si une enchère de numéro de vente numv existe
 */
int exists(struct enchere_list *list, u_int32_t numv){
    while(list != NULL)
    {
        if(list->enchere.NUMV == numv)
            return 1;
        list = list->next;
    }
    return 0;
}

/**
 * permet de libérer la mémoire allouée pour une liste d'enchère
 */
void free_enchere_list(struct enchere_list *list)   //libère la liste d'enchères
{
    if(list == NULL)
        return;
    if(list->next != NULL)
        free_enchere_list(list->next);
    free(list);
}

/**
 * @returns la somme de la taille de chaque struct enchere dans une liste
 */
size_t sizeof_enchere_list(struct enchere_list *list)
{
    size_t size = 0;
    while(list != NULL)
    {
        size += sizeof_enchere();
        list = list->next;
    }
    return size;
}

/**
 * Prend un struct enchere_list et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int enchere_list_to_buf(struct enchere_list *list, char *buffer)
{
    int size;
    int enchere_size = sizeof_enchere();
    int index = 0;
    char *enchere;
    while(list != NULL)
    {
        enchere = malloc(enchere_size);
        memset(enchere, 0, enchere_size);
        size = enchere_to_buf(list->enchere, enchere);
        memcpy(buffer+index, enchere, size);
        index += size;
        list = list->next;
        free(enchere);
    }
    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct enchere_list
 * nb est l'entier donné dans le code 81 (= le nombre d'enchères dans la liste)
 * 
 * @returns le struct enchere_list
 */
struct enchere_list *buf_to_enchere_list(char *buffer, int nb)
{
    struct enchere_list *list = NULL;
    int index = 0;
    for(int i = 0; i < nb; i++)
    {
        list = add_enchere(list, buf_to_enchere(buffer+index));
        index += sizeof_enchere();
    }
    return list;
}

/**
 * Concatène list2 à la fin de list1
 */
struct enchere_list *concat_enchere_list(struct enchere_list *list1, struct enchere_list *list2)
{
    if(list1 == NULL)
        return list2;
    else if(list2 == NULL)
        return list1;

    struct enchere_list *visiting_list = list1;

    while(visiting_list->next != NULL)
        visiting_list = visiting_list->next;

    visiting_list->next = list2;
    return list1;
}

/** 
 * @returns la liste d'encheres
 */
struct enchere_list *recv_enchere_list(int socket, u_int32_t nb)
{
    struct enchere_list *list = NULL;
    int size = sizeof_enchere() * nb;
    char *buffer_of_list = malloc(size); // on alloue un buffer qui récupèrera les infos concaténées après le message
    if(recv(socket, buffer_of_list, size, 0) < size)
    {
        perror("recv_enchere_list:recv");
        return NULL;
    }
    list = concat_enchere_list(list, buf_to_enchere_list(buffer_of_list, nb)); // on ajoute récupère tous les éléments de la liste (infos concaténées)
    return list;
}
