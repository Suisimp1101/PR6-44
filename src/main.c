#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "main.h"
#include "util.h"
#include "liaison.h"
#include "enchere.h"

int socket_udp_send;    // socket udp utilisé pour envoyer des messages en multicast
int socket_encheres;    // socket udp utilisé pour recevoir des messages du groupe enchères
int socket_liaison;     // socket udp utilisé pour recevoir des messages du groupe liaison

int id;                 // id du pair
int nb_peer;            // nombre de pairs dans le groupe d'enchères

int main()
{
    socket_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);

    int can_join_auction = join_auction(socket_udp_send);
    printf("retour de join auction : %i\n", can_join_auction); // DEBUG
    if(!can_join_auction)
    {
        id = 0;
        nb_peer = 1;
        socket_encheres = join_group(ADRESSE_ENCHERES, PORT_ENCHERES); // TODO : mise en place du système d'enchères
        socket_liaison = join_group(ADRESSE_LIAISON, PORT_LIAISON);

        struct sockaddr_in6 new_peer;
        socklen_t new_peer_length = sizeof(new_peer);

        int size_of_code3 = sizeof_buffer(3); // taille de l'espace à allouer pour le message de code 3
        char *recv_buf = malloc(size_of_code3);
        memset(recv_buf, 0, size_of_code3);

        recvfrom(socket_liaison, recv_buf, size_of_code3, 0, (struct sockaddr *)&new_peer, &new_peer_length);
        struct message code3 = bufToMessage(recv_buf);

        free(recv_buf);

        if (code3.CODE != 3)
        {
            // si le code reçu n'est pas 3
            goto exit; // à changer par coupure de connexion avec le pair p et reprendre l'écoute
        }
        
        int client_tcp = socket(AF_INET6, SOCK_STREAM, 0);

        new_peer.sin6_port = htons(PORT_PERSO); // on envoie le message tcp par le port perso

        if(connect(client_tcp, (struct sockaddr *)&new_peer, sizeof(new_peer)) < 0)
        {
            perror("main:connect");
            goto exit; // à changer par revenir à l'écoute
        }

        struct message msg;
        memset(&msg, 0, sizeof(msg));
        msg.CODE = 4;
        msg.ID = htons(id);


    // -------------------------------------------DEBUG-------------------------------------------
        int server_tcp = init_tcp_server(0); // 0 pour le moment, peut changer, donne un port libre

        // on récupère le sockaddr_in6 de ce pair
        struct sockaddr_in6 self_ip;
        memset(&self_ip, 0, sizeof(self_ip));
        socklen_t self_ip_length = sizeof(self_ip);
        if (getsockname(server_tcp, (struct sockaddr *)&self_ip, &self_ip_length) < 0) // on récupère l'adresse
        {
            perror("main:getsockname");
            goto exit;
        }
        char *adresse_ip_string = malloc(sizeof(char) * INET6_ADDRSTRLEN); // on affiche l'adresse (pour le debug)
        inet_ntop(AF_INET6, &self_ip, adresse_ip_string, INET6_ADDRSTRLEN);
        printf("adresse ip : %s, port : %i\n", adresse_ip_string, self_ip.sin6_port);

        msg.IP = self_ip; // on envoie un sockaddr_in6 de ce pair
        msg.PORT = self_ip.sin6_port;

        char *code4_buf = malloc(sizeof_buffer(4));
        int size = messageToBuf(msg, code4_buf);
        int sent = send(client_tcp, code4_buf, size, 0); // envoie du message de code4
        free(code4_buf);
        if(sent < 0)
            perror("main:send tcp");

        int sock_client = accept(server_tcp, NULL, NULL);
        if (sock_client < 0)
        {
            perror("main:accept");
            goto exit;
        }
        char *code5_buf = malloc(sizeof_buffer(5)); // pour le moment permet de debug, à convertir en struct message
        recv(sock_client, code5_buf, sizeof(code5_buf), 0);
        struct message code5 = bufToMessage(code5_buf);
        free(code5_buf);
        printf("reçu à la fin : %i\n", code5.CODE);

        // TODO : mettre en place les threads

        // TODO : free() et close() les bons pointeurs
        close(sock_client);
        close(server_tcp);
        close(client_tcp);
        free(adresse_ip_string);

    // -------------------------------------------DEBUG-------------------------------------------
    }

    exit :
        close(socket_encheres);
        close(socket_liaison);
        close(socket_udp_send);

        return 0;
}
