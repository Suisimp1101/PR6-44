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
    sock_tcp = init_tcp_server(PORT_PERSO);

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
            int sock_client = accept(sock_tcp, NULL, NULL); // serveur tcp accepte une connexion d'un pair faisant partie du système d'enchères

            char *buf_of_struct = malloc(sizeof(msg.CODE) + sizeof(msg.ID) + sizeof(msg.IP) + sizeof(msg.PORT));
            recv(sock_client, buf_of_struct, sizeof(buf_of_struct), 0); // on récupère les infos du pair faisant partie du système d'enchères
            struct message code4 = bufToMessage(buf_of_struct); // on convertit les données en un struct message

            // -----------------------------------------------------------------DEBUG-----------------------------------------------------------------
            char *adresse_ip_string = malloc(sizeof(char) * INET6_ADDRSTRLEN); // affichage de l'adresse reçue du message de code 4
            inet_ntop(AF_INET6, &code4.IP, adresse_ip_string, INET6_ADDRSTRLEN);
            printf("code reçu : %i, adresse : %s, ntohs(port) : %i\n", code4.CODE, adresse_ip_string, ntohs(code4.PORT));

            int sock_tcp_client = socket(PF_INET6, SOCK_STREAM, 0); // initialisation du socket client (étape 4 du b)
            if(connect(sock_tcp_client, (struct sockaddr *)&code4.IP, sizeof(code4.IP)) < 0)
            {
                perror("join_auction:connect");
            }

            send(sock_tcp_client, "OUI\0", 4, 0); // TODO : envoyer le message conforme (sert de debug pour le moment)

            // -----------------------------------------------------------------DEBUG-----------------------------------------------------------------

            close(sock_tcp);
            close(sock_tcp_client);
            return 1;
        }
    }
    close(sock_tcp);
    return 0;
}
