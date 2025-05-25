#ifndef LIAISON_H
#define LIAISON_H

#define ADRESSE_LIAISON "ff12::1:2:3"   // adresse utilisée pour le groupe multicast liaison
#define PORT_LIAISON 28080               // port utilisé pour le multicast liaison

#define ADRESSE_ENCHERES "ff12::4:5:6"  // adresse utilisée pour le groupe multicast encheres (qu'on récupère quand un pair forme le système d'enchères)
#define PORT_ENCHERES 28081              // port utilisé pour le multicast liaison

#define T2 1 // durée d'attente en seconde

#include <openssl/ssl.h>
#include <arpa/inet.h>
#include "peer_info.h"
#include "struct_enchere.h"

int join_auction(struct sockaddr_in6 self_ip, int *id, int *nb_peer, struct peer_info_list **peer_list, struct in6_addr *adr_encheres, u_int16_t *port_encheres, char public_key[113], struct enchere_list **enchere_list);
struct message get_code50_51(struct message *code5, struct peer_info_list *peer_list, int id);
struct message recv_code50_51(SSL *ssl);
int send_code7(SSL *ssl, u_int16_t id, struct in6_addr encheres_ip, u_int16_t encheres_port, u_int32_t nb, struct in6_addr q_ip, u_int16_t q_port, char *cle, struct peer_info_list *list);
struct peer_info_list *recv_peerinfo_list(SSL *ssl, u_int32_t nb);

#endif
