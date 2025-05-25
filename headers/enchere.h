#ifndef ENCHERE_H
#define ENCHERE_H

#include <arpa/inet.h>
#include <sys/types.h>
#include <openssl/ssl.h>
#include "struct_enchere.h"
#include "peer_info.h"

int start_auction(int sock_udp_send, u_int16_t id, u_int16_t *cpt, u_int32_t prix, struct enchere_list **list, struct in6_addr adresse, u_int16_t port);
int outbid(int sock_udp_send, u_int16_t id, u_int32_t numv, u_int32_t prix, struct in6_addr adresse, u_int16_t port);
int select_code10(int sock_udp_send, struct enchere_list **list, u_int16_t id, u_int32_t numv, u_int32_t prix, struct in6_addr adresse, u_int16_t port, EVP_PKEY *pkey);
struct message get_code8(struct enchere enchere);
void recv_code8(u_int16_t id, struct enchere_list **list, struct enchere enchere);
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code9(u_int16_t id, struct enchere_list *list, struct enchere enchere, int sock_udp_send, struct in6_addr adresse, u_int16_t port, volatile int consensus);
struct message get_code10(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code10(struct enchere_list **list, struct enchere enchere);
int send_code13(int sock_udp, u_int16_t id, struct in6_addr adr, int port);
void recv_code13(u_int16_t id, struct peer_info_list **list);
struct message get_code14(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code14(u_int16_t id, u_int32_t numv);
struct message get_code15(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code15(u_int16_t id, u_int32_t numv);
struct message get_code16(u_int16_t id, u_int32_t numv);
void recv_code16(u_int16_t id, u_int32_t numv);
struct message get_code17(u_int16_t id, u_int32_t numv);
void recv_code17(u_int16_t id, u_int32_t numv);
struct message get_code18(u_int16_t id, u_int16_t nb);
void recv_code18(u_int16_t id, u_int16_t nb);
int send_code81(SSL *ssl, struct enchere_list *enchere_list);
void recv_code81(SSL *ssl, struct enchere_list **list);

#endif