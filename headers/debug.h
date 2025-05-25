#ifndef DEBUG_H
#define DEBUG_H

#include "peer_info.h"

void print_message(struct message msg);
void print_peerinfo(struct peer_info info);
void print_peerinfo_list(struct peer_info_list *list);
void print_buffer_binary(const unsigned char *buffer, int length);

#endif
