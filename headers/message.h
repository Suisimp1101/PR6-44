#ifndef MESSAGE_H
#define MESSAGE_H

#include <arpa/inet.h>
#include <sys/types.h>

struct message
{
    u_int8_t CODE;          // le code du message
    u_int16_t ID;           // identifiant
    u_int8_t LMESS;         // longueur d'un message
    u_int8_t LSIG;          // longueur d'une signature
    char *MESS;             // le message
    char *SIG;              // la signature
    struct in6_addr IP;     // une adresse IP
    u_int16_t PORT;         // un port
    char CLE[113];          // une clé (cryptage) d'une taille de 113 octets
    u_int32_t NUMV;         // numéro de vente
    u_int32_t PRIX;         // prix de vente
    u_int16_t NB;
};

struct message get_message(u_int8_t code, u_int16_t id, u_int8_t lmess, u_int8_t lsig, char *mess, char *sig, struct in6_addr *ip, u_int16_t port, char *cle, u_int32_t numv, u_int32_t prix, u_int16_t nb);
size_t sizeof_buffer(u_int8_t code);
size_t get_max_size();
int message_to_buf(struct message, char *buffer);
struct message buf_to_message(char *buffer);
int send_message(int socket, struct message msg, struct sockaddr_in6 *address);
struct message recv_message(int socket, int code, struct sockaddr_in6 *address, socklen_t *address_size);

#endif
