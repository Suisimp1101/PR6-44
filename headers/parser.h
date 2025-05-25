#ifndef PARSER_H
#define PARSER_H

#include <sys/types.h>
#include <pthread.h>
#include "struct_enchere.h"

int parse_input(char *buffer);  //lit les entrées dans le terminal
void treat_parse(int res, int sock_udp_send, u_int16_t id, u_int16_t *cpt, struct enchere_list **list, struct in6_addr adresse_enchere, u_int16_t port, volatile int *sig, pthread_mutex_t *sig_lock);
u_int32_t ask_price();
u_int32_t ask_numv(struct enchere_list *list);

#endif