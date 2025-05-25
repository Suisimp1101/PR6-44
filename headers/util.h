#ifndef UTIL_H
#define UTIL_H

#include <arpa/inet.h>
#include <openssl/ssl.h>

#define PORT_PERSO 28082
extern char *INTERFACE_LOCALE;

struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT);
struct sockaddr_in6 get_sockaddr_from_string(char *ADRESSE, int PORT);
int init_tcp_server(int PORT);
int join_group(char *ADRESSE, int PORT);
int join_group_in6addr(struct in6_addr ADRESSE, int PORT);
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT);
struct sockaddr_in6 get_group_address_in6addr(struct in6_addr ADRESSE, int PORT);
u_int8_t get_code_unknown_message(char *message, size_t size, int reading_sock, struct sockaddr_in6 *sender);
struct sockaddr_in6 *init_self_ip();
char *get_interface();
int read_select(int read_sock, int seconds);
void show_commands();
char *get_public_key_str(char *buf);

void init_keys(EVP_PKEY **pkey, EVP_PKEY **pubkey, char *pubkey_str,size_t *len);
int init_main(EVP_PKEY **pkey, EVP_PKEY **pubkey, char *pubkey_str, struct sockaddr_in6 *self_ip, size_t *len);

#endif
