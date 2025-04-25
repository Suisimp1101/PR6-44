#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/select.h>

#include "util.h"

/**
 * initialise un serveur tcp
 * @returns le socket du serveur tcp créé
 */
int init_tcp_server()
{
    int sock_serv_tcp = socket(PF_INET6, SOCK_STREAM, 0);

    struct sockaddr_in6 adr;
    memset(&adr, 0, sizeof(adr));
    adr.sin6_family = AF_INET6;
    adr.sin6_port = htons(PORT_PERSO);
    adr.sin6_addr = in6addr_any;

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

    struct sockaddr_in6 adr;
    memset(&adr, 0, sizeof(adr));
    adr.sin6_family = AF_INET6;
    adr.sin6_addr = in6addr_any;
    adr.sin6_port = htons(PORT);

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
 * TODO : prend un struct message et copie les données dans un buffer
 * 
 * @returns le buffer remplit
 */
char *messageToBuf(struct message)
{
}

/**
 * TODO : prend un buffer et retranscrit les données dans un struct message
 * 
 * @returns le struct message
 */
struct message bufToMessage(char *buf)
{
}
