#ifndef UTIL_H
#define UTIL_H

#include <sys/types.h>
#include <arpa/inet.h>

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
    char CLE[113];          // une clé (cryptage) d'une taille de 113 octets
    u_int32_t NUMV;         // numéro de vente
    u_int32_t PRIX;         // prix de vente
    u_int16_t NB;
};

struct peer_info
{
    u_int16_t ID;           // identifiant
    struct in6_addr IP;     // une adresse IP
    u_int16_t PORT;         // un port
    char CLE[113];          // une clé (cryptage) d'une taille de 113 octets
};

struct peer_info_list
{
    struct peer_info peer;
    struct peer_info_list *next;
};

struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT);
int init_tcp_server(int PORT);
int join_group(char *ADRESSE, int PORT);
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT);
int message_to_buf(struct message, char *buffer);
struct message buf_to_message(char *buffer);
size_t sizeof_buffer(u_int8_t code);
struct message get_message(u_int8_t code, u_int16_t id, u_int8_t lmess, u_int8_t lsig, char *mess, char *sig, struct in6_addr *ip, u_int16_t port, char *cle, u_int32_t numv, u_int32_t prix, u_int16_t nb);
void print_message(struct message msg);
struct peer_info get_peer_info(struct message msg);
struct peer_info_list *add_peer_info(struct peer_info_list *list, struct peer_info info);
int send_to_list(struct message msg, struct peer_info_list *list);
int peerinfo_to_buf(struct peer_info info, char *buffer);
struct peer_info buf_to_peerinfo(char *buffer);
int peerinfo_list_to_buf(struct peer_info_list *list, char *buffer);
struct peer_info_list *buf_to_peerinfo_list(char *buffer, int nb);


void print_peerinfo(struct peer_info info);
size_t sizeof_peerinfo(struct peer_info info);
size_t sizeof_peerinfo_list(struct peer_info_list *list);
void print_peerinfo_list(struct peer_info_list *list);

#endif
