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
int start_auction(int sock_udp_send, u_int16_t id, u_int16_t *cpt, u_int32_t prix, struct enchere_list **list)
{
    struct sockaddr_in6 adrsend = get_group_address(ADRESSE_ENCHERES, PORT_ENCHERES); // TODO : remplacer par le adresse enchere donné par le groupe (partie b)
    *cpt += 1;
    u_int32_t numv = get_numv(id, *cpt);

    struct enchere new_enchere = get_auction(id, numv, prix);
    struct message code8 = get_code8(new_enchere);
    *list = add_enchere(*list, new_enchere);
    return send_message(sock_udp_send, code8, &adrsend);
}

/**
 * permet de surrenchérir (envoie un message de code9)
 * @returns la taille du buffer envoyé
 */
int outbid(int sock_udp_send, u_int16_t id, u_int32_t numv, u_int32_t prix){
    struct sockaddr_in6 adrsend = get_group_address(ADRESSE_ENCHERES, PORT_ENCHERES); // TODO : remplacer par le adresse enchere donné par le groupe (partie b)

    struct message code9 = get_code9(id, numv, prix);
    return send_message(sock_udp_send, code9, &adrsend);
}

/**
 * @returns le message de code 8 en fonction d'un struct enchère
 */
struct message get_code8(struct enchere enchere)
{
    return get_message(8, enchere.ID, 0, 0, NULL, NULL, NULL , 0 , NULL, enchere.NUMV, enchere.PRIX, 0);
}

/**
 * @returns le message de code 9 en fonction d'un id, numv et d'un prix
 */
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(9, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
}

//TODO : le déplacer pour le consensus
struct message get_code10(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    return get_message(10, id, 0, 0, NULL, NULL, NULL, 0, NULL, numv, prix, 0);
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
struct enchere get_auction(u_int16_t id, u_int32_t numv, u_int32_t prix)
{
    struct enchere enchere;
    memset(&enchere, 0, sizeof(enchere));
    enchere.ID = id;
    enchere.NUMV = numv;
    enchere.PRIX = prix;
    return enchere;
}

/**
 * permet d'afficher les données d'une enchère
 */
void print_enchere(struct enchere enchere){         //affiche l'enchère
    printf("-------------------------------\n");
    printf("Numéro de vente : %i\n", enchere.NUMV);
    printf("ID du superviseur : %i\n", enchere.ID);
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

