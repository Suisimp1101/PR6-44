#ifndef ENCHERE_H
#define ENCHERE_H

#include <arpa/inet.h>
#include <sys/types.h>
#include <openssl/ssl.h>
#include "struct_enchere.h"

int start_auction(int sock_udp_send, u_int16_t id, u_int16_t *cpt, u_int32_t prix, struct enchere_list **list, struct in6_addr adresse, u_int16_t port);
int outbid(int sock_udp_send, u_int16_t id, u_int32_t numv, u_int32_t prix, struct in6_addr adresse, u_int16_t port);
struct message get_code8(struct enchere enchere);
void recv_code8(u_int16_t id, struct enchere_list **list, struct enchere enchere);
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code9(u_int16_t id, struct enchere_list *list, struct enchere enchere, int sock_udp_send, struct in6_addr adresse, u_int16_t port, volatile int consensus);
struct message get_code10(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code10(struct enchere_list **list, struct enchere enchere);
int send_code13(int sock_udp_send, u_int16_t id, struct in6_addr adr, int port);
struct message get_code14(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code14(u_int16_t id, u_int32_t numv);
struct message get_code15(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code15(u_int16_t id, u_int32_t numv);
int send_code81(SSL *ssl, struct enchere_list *enchere_list);
void recv_code81(SSL *ssl, struct enchere_list **list);

#endif