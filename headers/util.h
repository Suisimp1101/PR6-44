#ifndef UTIL_H
#define UTIL_H

#define INTERFACE_LOCALE "wlo1"     // interface multicast

#include <arpa/inet.h>

struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT);
struct sockaddr_in6 get_sockaddr_from_string(char *ADRESSE, int PORT);
int init_tcp_server(int PORT);
int join_group(char *ADRESSE, int PORT);
int join_group_in6addr(struct in6_addr ADRESSE, int PORT);
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT);
struct sockaddr_in6 get_group_address_in6addr(struct in6_addr ADRESSE, int PORT);
struct sockaddr_in6 init_self_ip(int sock);
int read_select(int read_sock, int seconds);
void show_commands();
char *get_public_key_str(char *buf);

#endif
