#ifndef UTIL_H
#define UTIL_H

#include <sys/types.h>
#include <arpa/inet.h>

#define BUFSIZE 4096
#define INITIAL_PRICE 1000          // prix initial d'une enchère

#define INTERFACE_LOCALE "wlo1"     // interface multicast
#define PORT_PERSO 8082             // port utilisé pour l'unicast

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
    char *CLE;              // une clé (cryptage) d'une taille de 113 octets
    u_int32_t NUMV;         // numéro de vente
    u_int32_t PRIX;         // prix de vente
    u_int16_t NB;
};

struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT);
int init_tcp_server(int PORT);
int join_group(char *ADRESSE, int PORT);
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT);
int messageToBuf(struct message, char *buffer);
struct message bufToMessage(char *buffer);
size_t sizeof_buffer(u_int8_t code);
struct message get_message(u_int8_t code, u_int16_t id, u_int8_t lmess, u_int8_t lsig, char *mess, char *sig, struct in6_addr *ip, u_int16_t port, char *cle, u_int32_t numv, u_int32_t prix, u_int16_t nb);

#endif
