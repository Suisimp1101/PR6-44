#ifndef PEER_SIGN_H
#define PEER_SIGN_H

#include <arpa/inet.h>
#include <sys/types.h>
#include "message.h"

struct peer_sign
{
    u_int16_t ID;                 // identifiant
    u_int8_t SLEN;                  // taille de signature
    unsigned char *SIGNATURE;     // signature
};

struct peer_sign_list
{
    struct peer_sign peer;          // les informations d'un pair
    struct peer_sign_list *next;    // l'adresse vers les informations du pair suivant (NULL pour la fin de la liste)
};

// fonctions sur les struct peer_sign
struct peer_sign get_peer_sign(u_int16_t id, size_t slen ,unsigned char *sign);
struct peer_sign get_peer_sign_from_msg(struct message msg);
size_t sizeof_peersign();
int peersign_to_buf(struct peer_sign signature, char *buffer);
struct peer_sign buf_to_peersign(char *buffer);

// fonctions sur les struct peer_sign_list
size_t sizeof_peersign_list(struct peer_sign_list *list);
struct peer_sign_list *add_peer_sign(struct peer_sign_list *list, struct peer_sign info);
struct peer_info_list *concat_peer_info_list(struct peer_info_list *list1, struct peer_info_list *list2);
int peersign_list_to_buf(struct peer_sign_list *list, char *buffer);
void free_sign_list(struct peer_sign_list *list);

#endif
