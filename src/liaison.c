#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

#include "liaison.h"
#include "util.h"
#include "message.h"
#include "peer_info.h"

#include "debug.h"

/**
 * fonction qui multidiffuse sur l’adresse liaison
 * une demande pour rejoindre le système d’enchères
 * 
 * @returns 1 si on reçoit une réponse d'un pair du système d'enchères, et 0 sinon
 */
int join_auction(int sock_udp, int *id)
{
    int server_tcp = init_tcp_server(PORT_PERSO);
    struct sockaddr_in6 adrsend = get_group_address(ADRESSE_LIAISON, PORT_LIAISON);

    struct message code3 = get_message(3, 0, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 0); // contient que 3 (les autres paramètres seront ignorés)
    char *code3_buf = malloc(sizeof_buffer(3));
    int size = message_to_buf(code3, code3_buf);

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

            size = sizeof_buffer(4);
            char *code4_buf = malloc(size);
            int received = recv(sock_client, code4_buf, size, 0); // on récupère les infos du pair faisant partie du système d'enchères
            if(received != size)
                perror("join_auction:recv");
            struct message code4 = buf_to_message(code4_buf); // on convertit les données en un struct message

            struct sockaddr_in6 code4_ip = get_sockaddr(code4.IP, code4.PORT);

            /*
            // DEBUG : affiche l'adresse de connexion reçue dans le message de code 4
            char *adresse_ip_string = malloc(sizeof(char) * INET6_ADDRSTRLEN); // affichage de l'adresse reçue du message de code 4
            inet_ntop(AF_INET6, &code4_ip, adresse_ip_string, INET6_ADDRSTRLEN);
            printf("code reçu : %i, adresse : %s, ntohs(port) : %i\n", code4.CODE, adresse_ip_string, ntohs(code4.PORT));
            free(adresse_ip_string);
            */

            int client_tcp = socket(PF_INET6, SOCK_STREAM, 0); // initialisation du socket client (étape 4 du b)
            if(connect(client_tcp, (struct sockaddr *)&code4_ip, sizeof(code4_ip)) < 0)
                perror("join_auction:connect");

            struct sockaddr_in6 tcp_serv_sockaddr;
            memset(&tcp_serv_sockaddr, 0, sizeof(tcp_serv_sockaddr));
            socklen_t tcp_serv_sockaddr_length = sizeof(tcp_serv_sockaddr);
            if(getsockname(server_tcp, (struct sockaddr *)&tcp_serv_sockaddr, &tcp_serv_sockaddr_length) < 0)
                perror("join_auction:getsockname");

            struct message code5 = get_message(5, code4.ID+1, 0, 0, NULL, NULL, &(tcp_serv_sockaddr.sin6_addr), tcp_serv_sockaddr.sin6_port, NULL, 0, 0, 0);
            // TODO : Jalon 3 - sécuriser les communications (CLE)
            char *code5_buf = malloc(sizeof_buffer(5));
            size = message_to_buf(code5, code5_buf);

            send(client_tcp, code5_buf, size, 0);
            free(code5_buf);

            size = (sizeof_buffer(51) > sizeof_buffer(50)) ? sizeof_buffer(51):sizeof_buffer(50); 
            // size vaut le max entre la taille d'un message de code 50 et 51 puisque qu'on peut recevoir l'un ou l'autre
            char *code50_51_buf = malloc(size);
            recv(client_tcp, code50_51_buf, size, 0);
            struct message code50_51 = buf_to_message(code50_51_buf);
            if(code50_51.CODE == 50)
            { // CODE = 50
                *id = code5.ID;
            }
            else
            { // CODE = 51
                *id = code50_51.ID;
            }

            size = sizeof_buffer(7) + sizeof(struct peer_info) * 4;
            char *code7_buf = malloc(size);
            recv(client_tcp, code7_buf, size, 0);
            struct message code7 = buf_to_message(code7_buf);
            struct peer_info_list *list = buf_to_peerinfo_list(code7_buf+sizeof_buffer(7), code7.NB-1);
            print_message(code7);
            print_peerinfo_list(list);
            free(code7_buf);

            close(server_tcp);
            close(client_tcp);
            return 1;
        }
    }
    close(server_tcp);
    return 0;
}
