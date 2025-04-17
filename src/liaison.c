#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <time.h>

#include "main.h"
#include "liaison.h"


/**
 * crée et renvoie le groupe de liaison
 */
struct sockaddr_in6 linking_group_init()
{
    struct sockaddr_in6 group_address;
    memset(&group_address, 0, sizeof(group_address));
    group_address.sin6_family = AF_INET6;
    inet_pton(AF_INET6, ADRESSE_LIAISON, &group_address.sin6_addr);
    group_address.sin6_port = htons(PORT_LIAISON);

    int ifindex = if_nametoindex(INTERFACE_LOCALE); // à changer en fonction de la machine
    group_address.sin6_scope_id = ifindex;

    return group_address;
}

/**
 * fonction qui multidiffuse sur l’adresse liaison, 
 * une demande pour rejoindre le système d’enchères
 * 
 * @returns 1 si on reçoit une réponse d'un pair du système d'enchères, et 0 sinon
 */
int join_auction()
{
    // TODO : mettre en place le système de reçue de message (communication TLS (TCP pour le moment), adresse perso)
    int sock_udp = socket(PF_INET6, SOCK_DGRAM, 0);
    int sock_tcp = socket(PF_INET6, SOCK_STREAM, 0);

    struct sockaddr_in6 adrsend;
    memset(&adrsend, 0, sizeof(adrsend));
    adrsend.sin6_family = AF_INET6;
    adrsend.sin6_port = htons(PORT_LIAISON);
    inet_pton(AF_INET6, ADRESSE_LIAISON, &adrsend.sin6_addr);

    struct message msg;
    memset(&msg, 0, sizeof(msg));

    msg.CODE = htons(3);

    // TODO : Jalon 2, sécuriser les communications
    msg.CLE = malloc(113);
    memset(msg.CLE, '\0', 113);

    fd_set set;
    FD_ZERO(&set);
    FD_SET(sock_tcp, &set);
    struct timeval timeout;
    memset(&timeout, 0, sizeof(timeout));
    timeout.tv_sec = T2; // temps d'attente avant de renvoyer une demande

    for (int i = 0; i < 3; i++)
    {
        sendto(sock_udp, &msg, sizeof(msg), 0, (struct sockaddr *)&adrsend, sizeof(adrsend));
        int ret = select(sock_udp + 1, &set, NULL, NULL, &timeout);
        if (ret == -1)
        {
            perror("select: join_auction"); // sinon on peut peut-être juste relancer une demande
            return -1;
        }
        else if (ret > 0)
        {
            return 1;
        }
    }
    return 0;
}
