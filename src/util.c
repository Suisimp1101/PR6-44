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
 * initialise un serveur tcp
 * @returns le socket du serveur tcp créé
 */
int init_tcp_server(int PORT)
{
    int sock_serv_tcp = socket(PF_INET6, SOCK_STREAM, 0);

    struct sockaddr_in6 adr;
    memset(&adr, 0, sizeof(adr));
    adr.sin6_family = AF_INET6;
    adr.sin6_port = htons(PORT);
    adr.sin6_addr = in6addr_any;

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

    struct sockaddr_in6 adr;
    memset(&adr, 0, sizeof(adr));
    adr.sin6_family = AF_INET6;
    adr.sin6_addr = in6addr_any;
    adr.sin6_port = htons(PORT);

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
 * TODO : mettre les htons (ou voir si on doit les avoir avant)
 * 
 * @returns la taille du buffer
 */
int messageToBuf(struct message msg, char *buffer)
{
    int index = 0;

    memcpy(buffer, &(msg.CODE), sizeof(msg.CODE)); // copie du code
    index += sizeof(msg.CODE);

    if(msg.CODE != 3 && msg.CODE != 50)
    {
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

        memcpy(buffer+index, &(msg.PORT), sizeof(msg.PORT)); // copie du port
        index += sizeof(msg.PORT);
    }

    if(msg.CODE == 5 || msg.CODE == 6)
    {
        if (msg.CLE == NULL)
        {
            msg.CLE = malloc(sizeof(char) * 60);
            memset(msg.CLE, 0, sizeof(char) * 60);
        }
        memcpy(buffer+index, msg.CLE, strlen(msg.CLE)); // copie de la clé
        index += strlen(msg.CLE);

        buffer[index] = 0;
        index += 1;
    }

    if(msg.CODE > 7 && msg.CODE < 17 && msg.CODE != 13)
    {
        memcpy(buffer+index, &(msg.NUMV), sizeof(msg.NUMV)); // copie de numv
        index += sizeof(msg.NUMV);

        if(msg.CODE != 16)
        {
            memcpy(buffer+index, &(msg.PRIX), sizeof(msg.PRIX)); // copie de prix
            index += sizeof(msg.PRIX);
        }
    }

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18)
    {
        memcpy(buffer+index, &(msg.NB), sizeof(msg.NB)); // copie de nb
        index += sizeof(msg.NB);
    }

    return index;
}

/**
 * prend un buffer et retranscrit les données dans un struct message
 * TODO : rajouter tous les ntohs
 * TODO : rajouter des commentaires
 * 
 * @returns le struct message
 */
struct message bufToMessage(char *buffer)
{
    struct message msg;
    memset(&msg, 0, sizeof(msg));

    memcpy(&(msg.CODE), buffer, sizeof(msg.CODE));

    int index = 0;
    index += sizeof(msg.CODE);

    if(msg.CODE != 3 && msg.CODE != 50)
    {
        memcpy(&(msg.ID), buffer + index, sizeof(msg.ID));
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
        memcpy(msg.CLE, buffer+index, strlen(buffer + index));
        index += strlen(buffer + index);
        index += 1;
    }

    if(msg.CODE > 7 && msg.CODE < 17 && msg.CODE != 13)
    {
        memcpy(&(msg.NUMV), buffer+index, sizeof(msg.NUMV));
        index += sizeof(msg.NUMV);

        if(msg.CODE != 16)
        {
            memcpy(&(msg.PRIX), buffer+index, sizeof(msg.PRIX));
            index += sizeof(msg.PRIX);
        }
    }

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18)
    {
        memcpy(&(msg.NB), buffer+index, sizeof(msg.NB));
        index += sizeof(msg.NB);
    }

    return msg;
}

/**
 * @returns la taille de l'espace à allouer pour un buffer en fonction du code du message
 */
size_t sizeof_buffer(int code)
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
    {
        msg.CLE = malloc(sizeof(char) * 60);
        memset(msg.CLE, 0, sizeof(char) * 60);
        size += sizeof(msg.CLE);
        free(msg.CLE);
    }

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
