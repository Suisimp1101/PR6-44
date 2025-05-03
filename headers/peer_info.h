#ifndef PEER_INFO_H
#define PEER_INFO_H

#include <arpa/inet.h>
#include <sys/types.h>

struct peer_info
{
    u_int16_t ID;           // identifiant
    struct in6_addr IP;     // une adresse IP
    u_int16_t PORT;         // un port
    char CLE[113];          // une clé (cryptage) d'une taille de 113 octets
};

struct peer_info_list
{
    struct peer_info peer;          // les informations d'un pair
    struct peer_info_list *next;    // l'adresse vers les informations du pair suivant (NULL pour la fin de la liste)
};

struct peer_info get_peer_info(struct message msg);
size_t sizeof_peerinfo(struct peer_info info);
int peerinfo_to_buf(struct peer_info info, char *buffer);
struct peer_info buf_to_peerinfo(char *buffer);


size_t sizeof_peerinfo_list(struct peer_info_list *list);
struct peer_info_list *add_peer_info(struct peer_info_list *list, struct peer_info info);
int peerinfo_list_to_buf(struct peer_info_list *list, char *buffer);
struct peer_info_list *buf_to_peerinfo_list(char *buffer, int nb);
int send_to_list(struct message msg, struct peer_info_list *list);

#endif
