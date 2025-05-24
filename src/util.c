#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <openssl/ssl.h>
#include <openssl/evp.h>

#include "key.h"
#include "util.h"
#include "message.h"

char *INTERFACE_LOCALE = NULL;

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
 * @returns un struct sockaddr_in6 de sa propre adresse ip
 */
struct sockaddr_in6 *init_self_ip()
{
    struct ifaddrs *ifaddr, *current_addr;
    char adresse[INET6_ADDRSTRLEN];

    if(getifaddrs(&ifaddr))
    {
        perror("init_self_ip_ifaddrs:getifaddrs");
        return NULL;
    }

    for(current_addr = ifaddr; current_addr != NULL; current_addr = current_addr->ifa_next)
    {
        if(current_addr != NULL && current_addr->ifa_addr->sa_family == AF_INET6)
        {
            struct sockaddr_in6 *actual_address = (struct sockaddr_in6 *) current_addr->ifa_addr;
            if(inet_ntop(AF_INET6, &actual_address->sin6_addr, adresse, INET6_ADDRSTRLEN) == NULL)
                perror("init_self_ip:inet_ntop");
            if(strncmp(adresse, "fe80", 4) != 0 && strcmp(adresse, "::1") != 0)
            {
                struct sockaddr_in6 *ret = malloc(sizeof(struct sockaddr_in6));
                *ret = *actual_address;
                freeifaddrs(ifaddr);
                return ret;
            }
        }
    }
    freeifaddrs(ifaddr);
    return NULL;
}

/**
 * @returns une interface locale qui permet le multicast
 */
char *get_interface()
{
    struct ifaddrs *ifaddr, *current_addr;

    if(getifaddrs(&ifaddr))
    {
        perror("init_self_ip_ifaddrs:getifaddrs");
        return NULL;
    }

    for(current_addr = ifaddr; current_addr != NULL; current_addr = current_addr->ifa_next)
    {
        if(!current_addr->ifa_addr) 
            continue;

        if(current_addr->ifa_addr->sa_family == AF_INET6 && (current_addr->ifa_flags & IFF_MULTICAST) && !(current_addr->ifa_flags & IFF_LOOPBACK)) // TODO : pareil que le précédent
        {
            struct sockaddr_in6 *addr = (struct sockaddr_in6 *)current_addr->ifa_addr;
            if(!IN6_IS_ADDR_LINKLOCAL(&addr->sin6_addr))
            {
                char *ret = strdup(current_addr->ifa_name);
                freeifaddrs(ifaddr);
                return ret;
            }
        }
    }
    freeifaddrs(ifaddr);
    return NULL;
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
 * @returns le code du message reçu et met le message dans le buffer
 */
u_int8_t get_code_unknown_message(char *message, int reading_sock, struct sockaddr_in6 *sender){
    socklen_t addr_size = sizeof(struct sockaddr_in6);
    ssize_t n = recvfrom(reading_sock, message, get_max_size(), 0, (struct sockaddr *)sender, &addr_size);
    if (n < 0) { perror("recv"); }
    return *(u_int8_t *)message;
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
    if (fread(buf, 1, 113, f) < 113) {
        perror("get_public_key_str:fread");
        fclose(f);
        return NULL;
    }
    fclose(f);
    return buf;
}

/**
 * Initialise les clés
 */
void init_keys(EVP_PKEY **pkey, EVP_PKEY **pubkey, char *pubkey_str, size_t *len)
{
    generate_ed25519_key("public-key.pem", "private-key.pem"); //On génète une pair de clé publique/privée
	*pkey = convert_private_key_to_evp_pkey("private-key.pem") ; //Clé privée
    *pubkey = convert_public_key_to_evp_pkey("public-key.pem") ; //Clé publique
    *len = evp_pkey_to_pem(*pubkey, pubkey_str);
}

/**
 * Initialise les données nécessaires dans le programme
 */
int init_main(EVP_PKEY **pkey, EVP_PKEY **pubkey, char *pubkey_str, struct sockaddr_in6 *self_ip, size_t *len)
{
    SSL_library_init();
    init_keys(pkey, pubkey, pubkey_str,len);
    INTERFACE_LOCALE = get_interface();
    struct sockaddr_in6 *ip = init_self_ip();
    if(ip == NULL)
    {
        printf("Aucune adresse n'est utilisable");
        return 1;
    }
    *self_ip = *ip;
    self_ip->sin6_port = htons(PORT_PERSO);
    free(ip);
    return 0;
}
