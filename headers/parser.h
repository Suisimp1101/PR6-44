#ifndef PARSER_H
#define PARSER_H

#include <sys/types.h>

int parse_input(char *buffer);  //lit les entrées dans le terminal
void treat_parse(int res, int sock_udp_send, u_int16_t id, u_int16_t *cpt, struct enchere_list **list);
u_int32_t ask_price();
u_int32_t ask_numv(struct enchere_list *list);

#endif