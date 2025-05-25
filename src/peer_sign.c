#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "message.h"
#include "peer_sign.h"
#include "util.h"

#include "debug.h"

/*******************************************************peer_sign*******************************************************/

/**
 * @returns le struct peer_sign des arguments
 */
struct peer_sign get_peer_sign(u_int16_t id, size_t slen ,unsigned char *sign)
{
    struct peer_sign signature;
    memset(&signature, 0, sizeof(signature));
    signature.ID = id;
    signature.SLEN = slen;
    signature.SIGNATURE = sign;
    return signature;
}

/**
 * @returns le struct peer_sign d'un message
 */
struct peer_sign get_peer_sign_from_msg(struct message msg)
{
    struct peer_sign signature;
    memset(&signature, 0, sizeof(signature));
    signature.ID = msg.ID;
    signature.SLEN = msg.LSIG;
    signature.SIGNATURE = (unsigned char *)msg.SIG;
    return signature;
}

/**
 * @returns la taille d'un peer_sign
 */
size_t sizeof_peersign()
{
    struct peer_sign signature;
    return sizeof(signature.ID) + sizeof(signature.SLEN) + 255;
}

/**
 * Prend un struct peer_sign et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int peersign_to_buf(struct peer_sign signature, char *buffer)
{
    int index = 0;
    signature.ID = htons(signature.ID);
    memcpy(buffer, &(signature.ID), sizeof(signature.ID));
    index += sizeof(signature.ID);

    memcpy(buffer+index, &(signature.SLEN), sizeof(signature.SLEN));
    index += sizeof(signature.SLEN);

    memcpy(buffer+index, signature.SIGNATURE, signature.SLEN);
    index += signature.SLEN;

    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct peer_sign
 * 
 * @returns le struct peer_sign
 */
struct peer_sign buf_to_peersign(char *buffer)
{
    struct peer_sign signature;
    memset(&signature, 0, sizeof(signature));

    int index = 0;
    memcpy(&(signature.ID), buffer + index, sizeof(signature.ID));
    signature.ID = ntohs(signature.ID);
    index += sizeof(signature.ID);

    memcpy(&(signature.SLEN), buffer+index, sizeof(signature.SLEN));
    index += sizeof(signature.SLEN);

    char *tmp = malloc(signature.SLEN);

    memcpy(tmp, buffer+index, signature.SLEN);
    index += signature.SLEN;
    signature.SIGNATURE = (unsigned char *)tmp;
    return signature;
}

/*****************************************************peer_sign_list*****************************************************/

/**
 * @returns la somme de la taille de chaque peer_sign dans une liste
 */
size_t sizeof_peersign_list(struct peer_sign_list *list)
{
    size_t size = 0;
    while(list != NULL)
    {
        size += sizeof_peersign();
        list = list->next;
    }
    return size;
}

/**
 * ajoute un élément (peer_sign) en tête de liste
 * 
 * @returns la nouvelle liste (le pointeur est correctement placé)
 */
struct peer_sign_list *add_peer_sign(struct peer_sign_list *list, struct peer_sign info)
{
    struct peer_sign_list *new_list = malloc(sizeof(struct peer_sign_list));
    memset(new_list, 0, sizeof(struct peer_sign_list));
    new_list->peer = info;
    new_list->next = list;
    return new_list;
}
/**
 * Concatène list2 à la fin de list1
 * @returns la liste concaténée
 */
struct peer_sign_list *concat_peer_sign_list(struct peer_sign_list *list1, struct peer_sign_list *list2)
{
    if(list1 == NULL)
        return list2;
    else if(list2 == NULL)
        return list1;

    struct peer_sign_list *visiting_list = list1;

    while(visiting_list->next != NULL)
        visiting_list = visiting_list->next;

    visiting_list->next = list2;
    return list1;
}


/**
 * Prend un struct peer_sign_list et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int peersign_list_to_buf(struct peer_sign_list *list, char *buffer)
{
    int size;
    int sign_size = sizeof_peersign();
    int index = 0;
    char *peersign;
    while(list != NULL)
    {
        peersign = malloc(sign_size);
        memset(peersign, 0, sign_size);
        size = peersign_to_buf(list->peer, peersign);
        memcpy(buffer+index, peersign, size);
        index += size;
        list = list->next;
        free(peersign);
    }
    return index;
}

/**
 * libère tout l'espace alloué par une liste
 */
void free_sign_list(struct peer_sign_list *list)
{
    if(list == NULL)
        return;
    if(list->next != NULL)
        free_sign_list(list->next);
    free(list);
}