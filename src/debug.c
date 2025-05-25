#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>

#include "util.h"
#include "message.h"
#include "peer_info.h"

/**
 * affiche le contenu d'un struct message
 */
void print_message(struct message msg)
{
    printf("-------------------------------\n");
    printf("CODE : %i\n", msg.CODE);

    if(msg.CODE != 3 && msg.CODE != 50) 
        printf("ID : %i\n", msg.ID);

    if(msg.CODE == 1 || msg.CODE == 2)
    {
        printf("LMESS : %i\nLSIG : %i\n", msg.LMESS, msg.LSIG);
        printf("MESS : \n"); 
        print_message(buf_to_message(msg.MESS));
        printf("FIN MESS\n");
    }

    if(msg.CODE > 3 && msg.CODE < 8)
    {
        struct sockaddr_in6 ip_to_print = get_sockaddr(msg.IP, msg.PORT);
        char *ip_address_buffer = malloc(sizeof(char) * INET6_ADDRSTRLEN);
        inet_ntop(AF_INET6, &ip_to_print, ip_address_buffer, INET6_ADDRSTRLEN);
        printf("IP : %s\n", ip_address_buffer);
        printf("PORT : %i\n", ntohs(msg.PORT));
        free(ip_address_buffer);
    }

    if(msg.CODE == 5 || msg.CODE == 6)
        printf("CLE : %s\n", msg.CLE);

    if(msg.CODE > 7 && msg.CODE < 17 && msg.CODE != 13)
    {
        printf("NUMV : %i\n", msg.NUMV);
        if(msg.CODE != 16)
            printf("PRIX : %i\n", msg.PRIX);
    }

    if(msg.CODE == 2 || msg.CODE == 7 || msg.CODE == 18)
        printf("NB : %i\n", msg.NB);

    printf("-------------------------------\n");
}

/**
 * Affiche le contenu d'un struct peer_info
 */
void print_peerinfo(struct peer_info info)
{
    printf("-------------------------------\n");
    printf("ID : %i\n", info.ID);
    char *ip_address_buffer = malloc(sizeof(char) * INET6_ADDRSTRLEN);
    inet_ntop(AF_INET6, &info.IP, ip_address_buffer, INET6_ADDRSTRLEN);
    printf("IP : %s\n", ip_address_buffer);
    printf("PORT : %i\n", ntohs(info.PORT));
    free(ip_address_buffer);
    printf("CLE : %s\n", info.CLE);
    printf("-------------------------------\n");
}

/**
 * affiche le contenu d'un struct peer_info_list
 */
void print_peerinfo_list(struct peer_info_list *list)
{
    if(list == NULL)
        printf("LISTE VIDE\n");
    while(list != NULL)
    {
        print_peerinfo(list->peer);
        list = list->next;
    }
}

void print_buffer_binary(const unsigned char *buffer, int length) {
    for (int i = 0; i < length; i++) {
        for (int bit = 7; bit >= 0; bit--) {
            printf("%d", (buffer[i] >> bit) & 1);
        }
        printf(" ");  // Espace entre chaque octet pour lisibilité
    }
    printf("\n");
}
