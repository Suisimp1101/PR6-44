#ifndef MAIN_H
#define MAIN_H

#include <sys/types.h>
#include <arpa/inet.h>

#define BUFSIZE 4096
#define INITIAL_PRICE 1000

#define INTERFACE_LOCALE "wlo1"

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

int main();
// void send_message(u_int8_t *cd, u_int16_t *id, u_int8_t *lmess, 
//     u_int8_t *lsig, char *mess, char *sig, struct sockaddr_in6 *ip, u_int16_t *port, 
//     char *cle, u_int32_t *numv, u_int32_t *prix, u_int16_t *nb);

#endif
