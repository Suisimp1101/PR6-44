#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/select.h>

#include "util.h"

/**
 * @returns le sockaddr_in6 d'une adresse et d'un port
 */
struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT)
{
    struct sockaddr_in6 address;
    memset(&address, 0, sizeof(address));

    address.sin6_family = AF_INET6;
    address.sin6_addr = ADRESSE;
    address.sin6_port = PORT;

    return address;
}

/**
 * initialise un serveur tcp
 * @returns le socket du serveur tcp créé
 */
int init_tcp_server(int PORT)
{
    int sock_serv_tcp = socket(PF_INET6, SOCK_STREAM, 0);

    struct sockaddr_in6 adr = get_sockaddr(in6addr_any, htons(PORT));

    if(bind(sock_serv_tcp, (struct sockaddr *)&adr, sizeof(adr)) < 0)
    {
        perror("init_tcp_server:bind");
        goto error_exit;
    }

    if(listen(sock_serv_tcp, 0) < 0)
    {
        perror("init_tcp_server:listen");
        goto error_exit;
    }

    return sock_serv_tcp;

    error_exit :
        close(sock_serv_tcp);
        return -1;
}

/**
 * @returns un socket abonné au groupe (d'adresse ADRESSE et au port PORT)
 */
int join_group(char *ADRESSE, int PORT)
{
    int sock = socket(PF_INET6, SOCK_DGRAM, 0);

    int ok = 1;
    if(setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &ok, sizeof(ok)) < 0)
    {
        perror("group_join:SO_REUSEADDR");
        goto error;
    }

    struct sockaddr_in6 adr = get_sockaddr(in6addr_any, htons(PORT));

    if (bind(sock, (struct sockaddr *)&adr, sizeof(adr)) == -1)
    {
        perror("group_join:bind");
        goto error;
    }

    struct ipv6_mreq group;
    memset(&group, 0, sizeof(group));
    inet_pton (AF_INET6, ADRESSE, &group.ipv6mr_multiaddr);
    group.ipv6mr_interface = if_nametoindex(INTERFACE_LOCALE);
    if(setsockopt(sock, IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof(group)) < 0)
    {
        perror("group_join:setsockopt");
        goto error;
    }

    return sock;

    error :
        close(sock);
        return -1;
}

/**
 * @returns le sockaddr_in6 d'un groupe
 */
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT)
{
    struct sockaddr_in6 group_address;
    memset(&group_address, 0, sizeof(group_address));
    group_address.sin6_family = AF_INET6;
    inet_pton(AF_INET6, ADRESSE, &group_address.sin6_addr);
    group_address.sin6_port = htons(PORT);

    int ifindex = if_nametoindex(INTERFACE_LOCALE); // à changer en fonction de la machine
    group_address.sin6_scope_id = ifindex;

    return group_address;
}

/**
 * Prend un struct message et copie les données dans le buffer
 * 
 * @returns la taille du buffer
 */
int message_to_buf(struct message msg, char *buffer)
{
    int index = 0;

    memcpy(buffer, &(msg.CODE), sizeof(msg.CODE)); // copie du code
    index += sizeof(msg.CODE);

    if(msg.CODE != 3 && msg.CODE != 50)
    {
        msg.ID = htons(msg.ID);
        memcpy(buffer+index, &(msg.ID), sizeof(msg.ID)); // copie de l'id
        index += sizeof(msg.ID);
    }

    if(msg.LMESS)
    {
        memcpy(buffer+index, &(msg.LMESS), sizeof(msg.LMESS)); // copie de lmess
        index += sizeof(msg.LMESS);

        memcpy(buffer+index, msg.MESS, strlen(msg.MESS)); // copie de mess
        index += strlen(msg.MESS);

        buffer[index] = 0;
        index += 1;
    }

    if(msg.LSIG)
    {
        memcpy(buffer+index, &(msg.LSIG), sizeof(msg.LSIG)); // copie de lsig
        index += sizeof(msg.LSIG);

        memcpy(buffer+index, msg.SIG, msg.LSIG); // copie de sig
        index += msg.LSIG;

        buffer[index] = 0;
        index += 1;
    }

    if(msg.CODE > 3 && msg.CODE < 8)
    {
        memcpy(buffer+index, &(msg.IP), sizeof(msg.IP)); // copie de l'ip
        index += sizeof(msg.IP);

        memcpy(buffer+index, &(msg.PORT), sizeof(msg.PORT)); // copie du port (à htons avant l'appel de fonction)
        index += sizeof(msg.PORT);
    }

    if(msg.CODE == 5 || msg.CODE == 6)
    {
        memcpy(buffer+index, msg.CLE, sizeof(msg.CLE)); // copie de la clé
        index += sizeof(msg.CLE);
    }

    if(msg.CODE > 7 && msg.CODE < 17 && msg.CODE != 13)
    {
        msg.NUMV = htonl(msg.NUMV);
        memcpy(buffer+index, &(msg.NUMV), sizeof(msg.NUMV)); // copie de numv
        index += sizeof(msg.NUMV);

        if(msg.CODE != 16)
        {
            msg.PRIX = htonl(msg.PRIX);
            memcpy(buffer+index, &(msg.PRIX), sizeof(msg.PRIX)); // copie de prix
            index += sizeof(msg.PRIX);
        }
    }

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18)
    {
        msg.NB = htons(msg.NB);
        memcpy(buffer+index, &(msg.NB), sizeof(msg.NB)); // copie de nb
        index += sizeof(msg.NB);
    }

    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct message
 * 
 * @returns le struct message
 */
struct message buf_to_message(char *buffer)
{
    struct message msg;
    memset(&msg, 0, sizeof(msg));

    memcpy(&(msg.CODE), buffer, sizeof(msg.CODE));

    int index = 0;
    index += sizeof(msg.CODE);

    if(msg.CODE != 3 && msg.CODE != 50)
    {
        memcpy(&(msg.ID), buffer + index, sizeof(msg.ID));
        msg.ID = ntohs(msg.ID);
        index += sizeof(msg.ID);
    }

    if(msg.CODE == 1 || msg.CODE == 2) // à modifier
    {
        memcpy(&(msg.LMESS), buffer+index, sizeof(msg.LMESS));
        index += sizeof(msg.LMESS);

        memcpy(msg.MESS, buffer+index, msg.LMESS);
        index += msg.LMESS;

        index += 1; // pas sûr

        memcpy(&(msg.LSIG), buffer+index, sizeof(msg.LSIG));
        index += sizeof(msg.LSIG);

        memcpy(msg.SIG, buffer+index, msg.LSIG);
        index += msg.LSIG;

        index += 1; // pas sûr
    }

    if(msg.CODE > 3 && msg.CODE < 8)
    {
        memcpy(&(msg.IP), buffer+index, sizeof(msg.IP));
        index += sizeof(msg.IP);

        memcpy(&(msg.PORT), buffer+index, sizeof(msg.PORT));
        index += sizeof(msg.PORT);
    }

    if(msg.CODE == 5 || msg.CODE == 6)
    {
        memcpy(msg.CLE, buffer+index, sizeof(msg.CLE));
        index += sizeof(msg.CLE);
    }

    if(msg.CODE > 7 && msg.CODE < 17 && msg.CODE != 13)
    {
        memcpy(&(msg.NUMV), buffer+index, sizeof(msg.NUMV));
        msg.NUMV = ntohl(msg.NUMV);
        index += sizeof(msg.NUMV);

        if(msg.CODE != 16)
        {
            memcpy(&(msg.PRIX), buffer+index, sizeof(msg.PRIX));
            msg.PRIX = ntohl(msg.PRIX);
            index += sizeof(msg.PRIX);
        }
    }

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18)
    {
        memcpy(&(msg.NB), buffer+index, sizeof(msg.NB));
        msg.NB = ntohs(msg.NB);
        index += sizeof(msg.NB);
    }

    return msg;
}

/**
 * @returns la taille de l'espace à allouer pour un buffer en fonction du code du message
 */
size_t sizeof_buffer(u_int8_t code)
{
    struct message msg;
    memset(&msg, 0, sizeof(msg));
    size_t size = 0;
    size += sizeof(msg.CODE);

    if(code != 3 && code != 50) 
        size += sizeof(msg.ID);

    if(code == 1 || code == 2) 
        size += sizeof(msg.LMESS) + sizeof(msg.MESS) + sizeof(msg.LSIG) + sizeof(msg.SIG);

    if(code > 3 && code < 8) 
        size += sizeof(msg.IP) + sizeof(msg.PORT);

    if(code == 5 || code == 6)
        size += sizeof(msg.CLE);

    if(code > 7 && code < 17 && code != 13)
    {
        size += sizeof(msg.NUMV);
        if(code != 16)
            size += sizeof(msg.PRIX);
    }

    if(code == 2 || code == 7 || code == 18)
        size += sizeof(msg.NB);

    return size;
}

/**
 * Construit et renvoie un struct message avec les paramètres donnés
 * Si un paramètre ne concerne pas le message à envoyer (qu'on détermine en fonction du code) il est ignoré
 * 
 * TODO : supprimer les if(x != NULL) (servent de debug pour le moment)
 * 
 * @returns le struct message construit à partir des paramètres
 */
struct message get_message(u_int8_t code, u_int16_t id, u_int8_t lmess, u_int8_t lsig, char *mess, char *sig, struct in6_addr *ip, u_int16_t port, char *cle, u_int32_t numv, u_int32_t prix, u_int16_t nb)
{
    struct message msg;
    memset(&msg, 0, sizeof(msg));

    msg.CODE = code;

    if(code != 3 && code != 50)
        msg.ID = id;

    if(code == 1 || code == 2)
    {
        msg.LMESS = lmess;
        if(mess != NULL) msg.MESS = mess;
        msg.LSIG = lsig;
        if(sig != NULL) msg.SIG = sig;
    }

    if(code > 3 && code < 8)
    {
        if(ip != NULL) msg.IP = *ip;
        msg.PORT = port;
    }

    if(code == 5 || code == 6)
    {
        if(cle != NULL) memcpy(&(msg.CLE), cle, 113);
        else memset(&(msg.CLE), 0, 113);
    }

    if(code > 7 && code < 17 && code != 13)
    {
        msg.NUMV = numv;
        if(code != 16)
            msg.PRIX = prix;
    }

    if(code == 2 || code == 7 || code == 18)
        msg.NB = nb;

    return msg;
}

/**
 * affiche le contenu d'un struct message
 */
void print_message(struct message msg)
{
    printf("-------------------------------\n");
    printf("CODE : %i\n", msg.CODE);

    if(msg.CODE != 3 && msg.CODE != 50) 
        printf("ID : %i\n", msg.ID);

    if(msg.CODE == 1 || msg.CODE == 2)
        printf("LMESS : %i\nMESS : %s\nLSIG : %i\nSIG : %s\n", msg.LMESS, msg.MESS, msg.LSIG, msg.SIG);

    if(msg.CODE > 3 && msg.CODE < 8)
    {
        struct sockaddr_in6 ip_to_print = get_sockaddr(msg.IP, msg.PORT);
        char *ip_address_buffer = malloc(sizeof(char) * INET6_ADDRSTRLEN);
        inet_ntop(AF_INET6, &ip_to_print, ip_address_buffer, INET6_ADDRSTRLEN);
        printf("IP : %s\n", ip_address_buffer);
        printf("PORT : %i\n", ntohs(msg.PORT));
        free(ip_address_buffer);
    }

    if(msg.CODE == 5 || msg.CODE == 6)
        printf("CLE : %s\n", msg.CLE);

    if(msg.CODE > 7 && msg.CODE < 17 && msg.CODE != 13)
    {
        printf("NUMV : %i\n", msg.NUMV);
        if(msg.CODE != 16)
            printf("PRIX : %i\n", msg.PRIX);
    }

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18)
        printf("NB : %i\n", msg.NB);

    printf("-------------------------------\n");
}

/**
 * Affiche le contenu d'un struct peer_info
 */
void print_peerinfo(struct peer_info info)
{
    printf("-------------------------------\n");

    printf("ID : %i\n", info.ID);

    struct sockaddr_in6 ip_to_print = get_sockaddr(info.IP, info.PORT);
    char *ip_address_buffer = malloc(sizeof(char) * INET6_ADDRSTRLEN);
    inet_ntop(AF_INET6, &ip_to_print, ip_address_buffer, INET6_ADDRSTRLEN);
    printf("IP : %s\n", ip_address_buffer);
    printf("PORT : %i\n", ntohs(info.PORT));
    free(ip_address_buffer);
    printf("CLE : %s\n", info.CLE);

    printf("-------------------------------\n");
}

/**
 * @returns la taille d'un peer_info
 */
size_t sizeof_peerinfo(struct peer_info info)
{
    return sizeof(info.ID) + sizeof(info.IP) + sizeof(info.PORT) + sizeof(info.CLE);
}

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
 * affiche le contenu d'un struct peer_info_list
 */
void print_peerinfo_list(struct peer_info_list *list)
{
    while(list != NULL)
    {
        print_peerinfo(list->peer);
        list = list->next;
    }
}
