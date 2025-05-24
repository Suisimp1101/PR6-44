#ifndef PEER_INFO_H
#define PEER_INFO_H

#include <arpa/inet.h>
#include <sys/types.h>
#include "message.h"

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

// fonctions sur les struct peer_info
struct peer_info get_peer_info(u_int16_t id, struct in6_addr ip, u_int16_t port, char *cle);
struct peer_info get_peer_info_from_msg(struct message msg);
size_t sizeof_peerinfo();
int peerinfo_to_buf(struct peer_info info, char *buffer);
struct peer_info buf_to_peerinfo(char *buffer);

// fonctions sur les struct peer_info_list
size_t sizeof_peerinfo_list(struct peer_info_list *list);
struct peer_info_list *add_peer_info(struct peer_info_list *list, struct peer_info info);
struct peer_info_list *concat_peer_info_list(struct peer_info_list *list1, struct peer_info_list *list2);
int peerinfo_list_to_buf(struct peer_info_list *list, char *buffer);
struct peer_info_list *buf_to_peerinfo_list(char *buffer, int nb);
int send_to_list(struct message msg, struct peer_info_list *list);
int available_id(struct peer_info_list *list, u_int16_t id);
u_int16_t get_available_id(struct peer_info_list *list, u_int16_t id);
struct peer_info *peerinfo_by_id(struct peer_info_list *list, u_int16_t id);
struct peer_info_list *remove_by_id(struct peer_info_list *list, u_int16_t id);
void free_list(struct peer_info_list *list);

#endif
