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
int join_auction(int sock_udp)
{
    int server_tcp = init_tcp_server(PORT_PERSO);
    struct sockaddr_in6 adrsend = get_group_address(ADRESSE_LIAISON, PORT_LIAISON);

    struct message msg;
    memset(&msg, 0, sizeof(msg));
    msg.CODE = 3;
    char *code3_buf = malloc(sizeof_buffer(3));
    int size = messageToBuf(msg, code3_buf);

    struct timeval timeout;
    fd_set readfds;

    for (int i = 0; i < 3; i++)
    {
        memset(&readfds, 0, sizeof(readfds));
        FD_ZERO(&readfds);
        FD_SET(server_tcp, &readfds);

        memset(&timeout, 0, sizeof(timeout));
        timeout.tv_sec = T2; // temps d'attente avant de renvoyer une demande
        timeout.tv_usec = 0;

        sendto(sock_udp, code3_buf, size, 0, (struct sockaddr *)&adrsend, sizeof(adrsend));
        int ret = select(server_tcp + 1, &readfds, NULL, NULL, &timeout);
        if (ret == -1)
        {
            free(code3_buf);
            perror("join_auction:select"); // sinon on peut peut-être juste relancer une demande
            close(server_tcp);
            return -1;
        }
        else if (ret > 0)
        {
            free(code3_buf);
            int sock_client = accept(server_tcp, NULL, NULL); // serveur tcp accepte une connexion d'un pair faisant partie du système d'enchères

            int size = sizeof_buffer(4);
            char *code4_buf = malloc(size);
            int received = recv(sock_client, code4_buf, size, 0); // on récupère les infos du pair faisant partie du système d'enchères
            if(received != size)
            {
                perror("join_auction:recv");
                return 0;
            }
            struct message code4 = bufToMessage(code4_buf); // on convertit les données en un struct message

            struct sockaddr_in6 code4_ip;
            memset(&code4_ip, 0, sizeof(code4_ip));
            code4_ip.sin6_family = AF_INET6;
            code4_ip.sin6_addr = code4.IP;
            code4_ip.sin6_port = code4.PORT;

            // -----------------------------------------------------------------DEBUG-----------------------------------------------------------------
            /*
            char *adresse_ip_string = malloc(sizeof(char) * INET6_ADDRSTRLEN); // affichage de l'adresse reçue du message de code 4
            inet_ntop(AF_INET6, &code4_ip, adresse_ip_string, INET6_ADDRSTRLEN);
            printf("code reçu : %i, adresse : %s, ntohs(port) : %i\n", code4.CODE, adresse_ip_string, ntohs(code4.PORT));
            free(adresse_ip_string);
            */

            int client_tcp = socket(PF_INET6, SOCK_STREAM, 0); // initialisation du socket client (étape 4 du b)
            if(connect(client_tcp, (struct sockaddr *)&code4_ip, sizeof(code4_ip)) < 0)
            {
                perror("join_auction:connect");
            }

            struct message code5;
            memset(&code5, 0, sizeof(code5)); // TODO : Jalon 3 - sécuriser les communications (CLE)
            code5.CODE = 5;
            char *code5_buf = malloc(sizeof_buffer(5));
            size = messageToBuf(code5, code5_buf);

            send(client_tcp, code5_buf, size, 0);
            free(code5_buf);

            // -----------------------------------------------------------------DEBUG-----------------------------------------------------------------

            close(server_tcp);
            close(client_tcp);
            return 1;
        }
    }
    close(server_tcp);
    return 0;
}
