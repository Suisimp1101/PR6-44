#ifndef UTIL_H
#define UTIL_H

#define INTERFACE_LOCALE "wlo1"     // interface multicast
#define PORT_PERSO 8082             // port utilisé pour l'unicast

struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT);
int init_tcp_server(int PORT);
int join_group(char *ADRESSE, int PORT);
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT);

#endif
