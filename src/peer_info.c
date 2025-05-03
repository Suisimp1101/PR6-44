#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "message.h"
#include "peer_info.h"
#include "util.h"

/**
 * @returns le struct peer_info d'un message
 */
struct peer_info get_peer_info(struct message msg)
{
    struct peer_info info;
    memset(&info, 0, sizeof(info));
    info.ID = msg.ID;
    info.IP = msg.IP;
    info.PORT = msg.PORT;
    memcpy(&(info.CLE), &(msg.CLE), sizeof(msg.CLE));
    return info;
}

/**
 * @returns la taille d'un peer_info
 */
size_t sizeof_peerinfo(struct peer_info info)
{
    return sizeof(info.ID) + sizeof(info.IP) + sizeof(info.PORT) + sizeof(info.CLE);
}

/**
 * Prend un struct peer_info et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int peerinfo_to_buf(struct peer_info info, char *buffer)
{
    int index = 0;
    info.ID = htons(info.ID);
    memcpy(buffer, &(info.ID), sizeof(info.ID));
    index += sizeof(info.ID);

    memcpy(buffer+index, &(info.IP), sizeof(info.IP));
    index += sizeof(info.IP);

    memcpy(buffer+index, &(info.PORT), sizeof(info.PORT));
    index += sizeof(info.PORT);

    memcpy(buffer+index, info.CLE, sizeof(info.CLE));
    index += sizeof(info.CLE);

    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct peer_info
 * 
 * @returns le struct peer_info
 */
struct peer_info buf_to_peerinfo(char *buffer)
{
    struct peer_info info;
    memset(&info, 0, sizeof(info));

    int index = 0;
    memcpy(&(info.ID), buffer + index, sizeof(info.ID));
    info.ID = ntohs(info.ID);
    index += sizeof(info.ID);

    memcpy(&(info.IP), buffer+index, sizeof(info.IP));
    index += sizeof(info.IP);

    memcpy(&(info.PORT), buffer+index, sizeof(info.PORT));
    index += sizeof(info.PORT);

    memcpy(info.CLE, buffer+index, sizeof(info.CLE));
    index += sizeof(buffer + index);

    return info;
}

/*****************************************************peer_info_list*****************************************************/

/**
 * @returns la somme de la taille de chaque peer_info dans une liste
 */
size_t sizeof_peerinfo_list(struct peer_info_list *list)
{
    size_t size = 0;
    while(list != NULL)
    {
        size += sizeof_peerinfo(list->peer);
        list = list->next;
    }
    return size;
}

/**
 * ajoute un élément (peer_info) en tête de liste
 * 
 * @returns la nouvelle liste (le pointeur est correctement placé)
 */
struct peer_info_list *add_peer_info(struct peer_info_list *list, struct peer_info info)
{
    struct peer_info_list *new_list = malloc(sizeof(struct peer_info_list));
    memset(new_list, 0, sizeof(struct peer_info_list));
    new_list->peer = info;
    new_list->next = list;
    return new_list;
}

/**
 * Prend un struct peer_info_list et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int peerinfo_list_to_buf(struct peer_info_list *list, char *buffer)
{
    int size;
    int current_info_size;
    int index = 0;
    char *peerinfo;
    while(list != NULL)
    {
        current_info_size = sizeof_peerinfo(list->peer);
        peerinfo = malloc(current_info_size);
        memset(peerinfo, 0, current_info_size);
        size = peerinfo_to_buf(list->peer, peerinfo);
        memcpy(buffer+index, peerinfo, size);
        index += size;
        list = list->next;
        free(peerinfo);
    }
    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct peer_info_list
 * nb est l'entier donné dans le message (voir code 7)
 * 
 * @returns le struct peer_info_list
 */
struct peer_info_list *buf_to_peerinfo_list(char *buffer, int nb)
{
    struct peer_info_list *list = NULL;
    int index = 0;
    for(int i = 0; i < nb; i++)
    {
        list = add_peer_info(list, buf_to_peerinfo(buffer+index));
        index += sizeof_peerinfo(list->peer);
    }
    return list;
}

/**
 * Envoie un message à tous les pairs enregistrés dans la liste peer_info_list
 * 
 * @returns le nombre d'échec d'envoi de message (donc le nombre de pair n'ayant pas reçu le message)
 */
int send_to_list(struct message msg, struct peer_info_list *list)
{
    int sockfd; // contient le socket utilisé pour envoyer les messages
    struct sockaddr_in6 current_peer; // adresse à laquelle on doit envoyer un message
    char *buf_of_msg = malloc(sizeof_buffer(msg.CODE)); // message à envoyer
    int size = message_to_buf(msg, buf_of_msg);
    int errors = 0; // le nombre d'erreur (messages non envoyés)
    while(list != NULL)
    {
        sockfd = socket(AF_INET6, SOCK_STREAM, 0);
        current_peer = get_sockaddr(list->peer.IP, list->peer.PORT);
        if(connect(sockfd, (struct sockaddr *)&current_peer, sizeof(current_peer)) < 0)
        {
            perror("send_to_list:connect");
            errors++;
            continue;
        }
        if(send(sockfd, buf_of_msg, size, 0) < 0)
        {
            perror("send_to_list:send");
            errors++;
            continue;
        }
        close(sockfd);
    }
    return errors;
}
