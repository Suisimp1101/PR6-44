#ifndef CONSENSUS_H
#define CONSENSUS_H

#include <sys/types.h>
#include <openssl/evp.h>
#include "peer_sign.h"
#include "struct_enchere.h"
#include "peer_info.h"

#define T1 5

void validated_message(char *message,struct enchere_list **enchere_list, struct peer_info_list **peer_list);
int send_code2(int socket, u_int16_t id, char *message, u_int8_t lmess, size_t slen , unsigned char *signature, int nb_validations, struct peer_sign_list *list,struct in6_addr adresse_encheres,u_int16_t port_encheres);
int send_code20(int socket, u_int16_t id, char *message, size_t slen , unsigned char *signature, int nb_validations, struct peer_sign_list *list, int nb_v,struct in6_addr adresse_encheres,u_int16_t port_encheres);
int read_consensus(int reading_sock, u_int16_t id, struct peer_info_list *peer_list , char *message, size_t len,  char *pubkey_str, int nb_peer);

#endif