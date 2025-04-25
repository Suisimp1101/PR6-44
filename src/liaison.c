#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

#include "util.h"
#include "liaison.h"

/**
 * fonction qui multidiffuse sur l’adresse liaison
 * une demande pour rejoindre le système d’enchères
 * 
 * @returns 1 si on reçoit une réponse d'un pair du système d'enchères, et 0 sinon
 */
int join_auction(int sock_udp, int sock_tcp)
{
    sock_tcp = init_tcp_server();

    struct sockaddr_in6 adrsend = get_group_address(ADRESSE_LIAISON, PORT_LIAISON);

    struct message msg;
    memset(&msg, 0, sizeof(msg));
    msg.CODE = 3;
    // TODO : Jalon 3, sécuriser les communications
    msg.CLE = malloc(113);
    memset(msg.CLE, '\0', 113);

    struct timeval timeout;
    fd_set readfds;

    for (int i = 0; i < 3; i++)
    {
        memset(&readfds, 0, sizeof(readfds));
        FD_ZERO(&readfds);
        FD_SET(sock_tcp, &readfds);

        memset(&timeout, 0, sizeof(timeout));
        timeout.tv_sec = T2; // temps d'attente avant de renvoyer une demande
        timeout.tv_usec = 0;

        sendto(sock_udp, &msg, sizeof(msg), 0, (struct sockaddr *)&adrsend, sizeof(adrsend)); // TODO : changer le send &msg par l'appel de fonction de messageToBuf
        int ret = select(sock_tcp + 1, &readfds, NULL, NULL, &timeout);
        if (ret == -1)
        {
            perror("join_auction:select"); // sinon on peut peut-être juste relancer une demande
            close(sock_tcp);
            return -1;
        }
        else if (ret > 0)
        {
            int sock_client = accept(sock_tcp, NULL, NULL);
            recv(sock_client, NULL, 0, 0);
            close(sock_tcp);
            return 1;
        }
    }
    close(sock_tcp);
    return 0;
}
