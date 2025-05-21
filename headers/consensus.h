#ifndef CONSENSUS_H
#define CONSENSUS_H

#include <openssl/evp.h>
#include "peer_sign.h"

#define T1 5

int send_code2(int socket, u_int16_t id, char *message, size_t slen , unsigned char *signature, struct sockaddr_in6 self_ip, int nb_validations, struct peer_sign_list *list);
int send_code20(int socket, u_int16_t id, char *message, size_t slen , unsigned char *signature, struct sockaddr_in6 self_ip, int nb_validations, struct peer_sign_list *list, int nb_v);
int read_consensus(int reading_sock , struct peer_info_list *peer_list , char *message);

#endif