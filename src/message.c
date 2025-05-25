#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#include "message.h"

/**
 * Construit et renvoie un struct message avec les paramètres donnés
 * Si un paramètre ne concerne pas le message à envoyer (qu'on détermine en fonction du code) il est ignoré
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
        if(cle != NULL) memcpy(&(msg.CLE), cle, sizeof(msg.CLE));
        else memset(&(msg.CLE), 0, sizeof(msg.CLE));
    }

    if(code > 7 && code < 17 && code != 13)
    {
        msg.NUMV = numv;
        if(code != 16)
            msg.PRIX = prix;
    }

    if(code == 2 || code == 7 || code == 18 || code == 20 || code == 81)
        msg.NB = nb;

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
        size += sizeof(msg.LMESS) + sizeof(msg.LSIG) + 255*2; // 255 est la taille max d'un mess et d'un sig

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

    if(code == 2 || code == 7 || code == 18 || code == 20 || code == 81)
        size += sizeof(msg.NB);

    return size;
}

/**
 * @returns la taille max possible d'un struct message si tous les champs sont remplis (cas impossible)
 */
size_t get_max_size()
{
    struct message msg;
    return sizeof(msg.CODE) + sizeof(msg.ID) + sizeof(msg.LMESS) + 255 + 
    sizeof(msg.LSIG) + 255 + sizeof(msg.IP) + sizeof(msg.PORT) + sizeof(msg.CLE) +
    sizeof(msg.NUMV) + sizeof(msg.PRIX) + sizeof(msg.PORT);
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

    if(msg.CODE == 1 || msg.CODE == 2)
    {
        memcpy(buffer+index, &(msg.LMESS), sizeof(msg.LMESS)); // copie de lmess
        index += sizeof(msg.LMESS);

        memcpy(buffer+index, msg.MESS, msg.LMESS); // copie de mess
        index += msg.LMESS;

        memcpy(buffer+index, &(msg.LSIG), sizeof(msg.LSIG)); // copie de lsig
        index += sizeof(msg.LSIG);

        memcpy(buffer+index, msg.SIG, msg.LSIG); // copie de sig
        index += msg.LSIG;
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

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18 || msg.CODE == 20 || msg.CODE == 81)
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

    if(msg.CODE == 1 || msg.CODE == 2)
    {
        memcpy(&(msg.LMESS), buffer+index, sizeof(msg.LMESS));
        index += sizeof(msg.LMESS);

        msg.MESS = malloc(msg.LMESS);
        memset(msg.MESS, 0, msg.LMESS);
        memcpy(msg.MESS, buffer+index, msg.LMESS);
        index += msg.LMESS;

        memcpy(&(msg.LSIG), buffer+index, sizeof(msg.LSIG));
        index += sizeof(msg.LSIG);

        msg.SIG = malloc(msg.LSIG);
        memset(msg.SIG, 0, msg.LSIG);
        memcpy(msg.SIG, buffer+index, msg.LSIG);
        index += msg.LSIG;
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

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18 || msg.CODE == 20 || msg.CODE == 81)
    {
        memcpy(&(msg.NB), buffer+index, sizeof(msg.NB));
        msg.NB = ntohs(msg.NB);
        index += sizeof(msg.NB);
    }

    return msg;
}

/**
 * Envoie un struct message dans le socket à l'adresse address si non NULL
 * 
 * @returns le nombre d'octets reçus et -1 s'il y a eu une erreur
 */
int send_message(int socket, struct message msg, struct sockaddr_in6 *address)
{
    int size = sizeof_buffer(msg.CODE);
    char *buffer = malloc(size);
    memset(buffer, 0, size);
    size = message_to_buf(msg, buffer);
    size_t length = (address == NULL) ? 0 : sizeof(*address);
    int ret = sendto(socket, buffer, size, 0, (struct sockaddr *)address, length);
    free(buffer);
    return ret;
}

/**
 * @returns le message reçu de taille recv_size (déterminé à l'aide du code donné) dans le socket (et remplit address et address_size si récupérable)
 */
struct message recv_message(int socket, int code, struct sockaddr_in6 *address, socklen_t *address_size)
{
    int recv_size = sizeof_buffer(code);
    char *buffer = malloc(recv_size);
    memset(buffer, 0, recv_size);
    if(recvfrom(socket, buffer, recv_size, 0, (struct sockaddr *)address, address_size) < 0)
        perror("recv_message:recvfrom");
    struct message msg = buf_to_message(buffer);
    free(buffer);
    return msg;
}