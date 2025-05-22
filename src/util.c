#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "util.h"

/**
 * @returns le sockaddr_in6 d'une adresse (en struct in6_addr) et d'un port (déjà en format network)
 */
struct sockaddr_in6 get_sockaddr(struct in6_addr ADRESSE, int PORT)
{
    struct sockaddr_in6 address;
    memset(&address, 0, sizeof(address));

    address.sin6_family = AF_INET6;
    address.sin6_addr = ADRESSE;
    address.sin6_port = PORT;

    return address;
}

/**
 * @returns le sockaddr_in6 d'une adresse (en string) et d'un port (en format host)
 */
struct sockaddr_in6 get_sockaddr_from_string(char *ADRESSE, int PORT)
{
    struct sockaddr_in6 address;
    memset(&address, 0, sizeof(address));

    address.sin6_family = AF_INET6;
    address.sin6_port = htons(PORT);

    if (!inet_pton(AF_INET6, ADRESSE, &(address.sin6_addr)))
        perror("get_sockaddr_from_string:inet_pton");

    return address;
}

/**
 * initialise un serveur tcp
 * @returns le socket du serveur tcp créé
 */
int init_tcp_server(int PORT)
{
    int sock_serv_tcp = socket(PF_INET6, SOCK_STREAM, 0);
    struct sockaddr_in6 adr = get_sockaddr(in6addr_any, htons(PORT));
    if(bind(sock_serv_tcp, (struct sockaddr *)&adr, sizeof(adr)) < 0)
    {
        perror("init_tcp_server:bind");
        goto error_exit;
    }
    if(listen(sock_serv_tcp, 0) < 0)
    {
        perror("init_tcp_server:listen");
        goto error_exit;
    }
    return sock_serv_tcp;

    error_exit :
        close(sock_serv_tcp);
        return -1;
}

/**
 * @returns un socket abonné au groupe (d'adresse ADRESSE et au port PORT)
 */
int join_group(char *ADRESSE, int PORT)
{
    int sock = socket(PF_INET6, SOCK_DGRAM, 0);

    int ok = 1;
    if(setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &ok, sizeof(ok)) < 0)
    {
        perror("group_join:SO_REUSEADDR");
        goto error;
    }

    struct sockaddr_in6 adr = get_sockaddr(in6addr_any, htons(PORT));

    if (bind(sock, (struct sockaddr *)&adr, sizeof(adr)) == -1)
    {
        perror("group_join:bind");
        goto error;
    }

    struct ipv6_mreq group;
    memset(&group, 0, sizeof(group));
    inet_pton (AF_INET6, ADRESSE, &group.ipv6mr_multiaddr);
    group.ipv6mr_interface = if_nametoindex(INTERFACE_LOCALE);
    if(setsockopt(sock, IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof(group)) < 0)
    {
        perror("group_join:setsockopt");
        goto error;
    }

    return sock;

    error :
        close(sock);
        return -1;
}

/**
 * @returns un socket abonné au groupe (d'adresse ADRESSE et au port PORT)
 */
int join_group_in6addr(struct in6_addr ADRESSE, int PORT)
{
    char *IP = malloc(INET6_ADDRSTRLEN);
    memset(IP, 0, INET6_ADDRSTRLEN);
    if(inet_ntop(AF_INET6, &ADRESSE, IP, INET6_ADDRSTRLEN) == NULL)
    {
        perror("join_group_in6addr:inet_ntop");
        return -1;
    }
    int sockfd = join_group(IP, PORT);
    free(IP);
    return sockfd;
}

/**
 * @returns le sockaddr_in6 d'un groupe
 */
struct sockaddr_in6 get_group_address(char *ADRESSE, int PORT)
{
    struct sockaddr_in6 group_address;
    memset(&group_address, 0, sizeof(group_address));
    group_address.sin6_family = AF_INET6;
    inet_pton(AF_INET6, ADRESSE, &group_address.sin6_addr);
    group_address.sin6_port = htons(PORT);

    int ifindex = if_nametoindex(INTERFACE_LOCALE); // à changer en fonction de la machine
    group_address.sin6_scope_id = ifindex;

    return group_address;
}

/**
 * @returns le sockaddr_in6 d'un groupe
 */
struct sockaddr_in6 get_group_address_in6addr(struct in6_addr ADRESSE, int PORT)
{
    char *IP = malloc(INET6_ADDRSTRLEN);
    memset(IP, 0, INET6_ADDRSTRLEN);
    if(inet_ntop(AF_INET6, &ADRESSE, IP, INET6_ADDRSTRLEN) == NULL)
        perror("join_group_in6addr:inet_ntop");
    struct sockaddr_in6 address = get_group_address(IP, PORT);
    free(IP);
    return address;
}

/**
 * @returns le sockaddr_in6 récupéré à l'aide de getsockname et du socket donné en paramètre
 */
struct sockaddr_in6 init_self_ip(int sock)
{
    struct sockaddr_in6 self_ip;
    socklen_t self_ip_length = sizeof(self_ip);
    memset(&self_ip, 0, self_ip_length);
    if (getsockname(sock, (struct sockaddr *)&self_ip, &self_ip_length) < 0) // on récupère l'adresse
        perror("init_self_ip:getsockname");
    return self_ip;
}

/**
 * @returns le résultat de select sur un socket en lecture donné en paramètre, avec un timeout donné en seconde en paramètre
 */
int read_select(int read_sock, int seconds)
{
    struct timeval timeout;
    fd_set readfds;

    memset(&readfds, 0, sizeof(readfds));
    FD_ZERO(&readfds);
    FD_SET(read_sock, &readfds);

    memset(&timeout, 0, sizeof(timeout));
    timeout.tv_sec = seconds;
    timeout.tv_usec = 0;

    return select(read_sock+1, &readfds, NULL, NULL, &timeout);
}

/**
 * affiche les commandes possibles à utiliser
 */
void show_commands(){
    printf("-------------------------------\n") ;
    printf("Saisissez une commande : \n");
    printf("commencer => lancer une enchère\n");
    printf("surrencherir => surrenchérir une enchère\n");
    printf("quitter => quitter une enchère\n");
    printf("afficher => afficher la liste des enchères\n");
    printf("-------------------------------\n") ;
}

/**
 * @returns une clé publique au format string (en fonction d'un fichier pem)
 */
char *get_public_key_str(char *buf)
{
    FILE *f = fopen("public-key.pem", "rb");
    if (!f) {
        perror("fopen");
        return NULL;
    }
    if (fgets(buf, 113, f) == NULL) {
        perror("get_public_key_str:fread");
        fclose(f);
        return NULL;
    }
    fclose(f);
    return buf;
}
