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
    struct sockaddr_in6 IP; // une adresse IP
    u_int16_t PORT;         // un port
    char *CLE;              // une clé (cryptage) d'une taille de 113 octets
    u_int32_t NUMV;         // numéro de vente
    u_int32_t PRIX;         // prix de vente
    u_int16_t NB;
};

int init_tcp_server(int PORT);
int join_group(char *ADRESSE, int PORT);
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT);
int messageToBuf(struct message, char *buffer);
struct message bufToMessage(char *buffer);
size_t sizeof_buffer(int code);

#endif
