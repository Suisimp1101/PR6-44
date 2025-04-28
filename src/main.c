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
int socket_tcp;         // socket tcp utilisé pour communiquer en unicast avec un autre pair

int id;                 // id du pair
int nb_peer;            // nombre de pairs dans le groupe d'enchères

int main()
{
    socket_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);

    int can_join_auction = join_auction(socket_udp_send, socket_tcp); // socket_tcp est vide, on pourrait enlever (à voir)
    printf("retour de join auction : %i\n", can_join_auction); // DEBUG
    if(!can_join_auction)
    {
        id = 0;
        nb_peer = 1;
        socket_encheres = join_group(ADRESSE_ENCHERES, PORT_ENCHERES); // TODO : mise en place du système d'enchères
        socket_liaison = join_group(ADRESSE_LIAISON, PORT_LIAISON);

        struct sockaddr_in6 new_peer;
        socklen_t new_peer_length = sizeof(new_peer);

        // TODO : utiliser bufToMessage() pour récupérer le struct message reçu sous forme de buffer
        void *recv_buf = malloc(sizeof(struct message) * BUFSIZE);
        memset(recv_buf, 0, BUFSIZE);

        recvfrom(socket_liaison, recv_buf, BUFSIZE, 0, (struct sockaddr *)&new_peer, &new_peer_length);
        if (((struct message *)recv_buf)->CODE != 3)
        {
            // si le code reçu n'est pas 3
            goto exit; // à changer par coupure de connexion avec le pair p et reprendre l'écoute
        }
        
        socket_tcp = socket(AF_INET6, SOCK_STREAM, 0);

        new_peer.sin6_port = htons(PORT_PERSO); // on envoie le message tcp par le port perso

        if(connect(socket_tcp, (struct sockaddr *)&new_peer, sizeof(new_peer)) < 0)
        {
            perror("main:connect");
            goto exit; // à changer par revenir à l'écoute
        }

        // TODO : formatage de message
        struct message msg;
        memset(&msg, 0, sizeof(msg));
        msg.CODE = 4;
        msg.ID = htons(id);


    // -------------------------------------------DEBUG-------------------------------------------
        int socket_tcp_serveur = init_tcp_server(0); // 0 pour le moment, peut changer, donne un port libre

        // on récupère le sockaddr_in6 de ce pair
        struct sockaddr_in6 self_ip;
        memset(&self_ip, 0, sizeof(self_ip));
        socklen_t self_ip_length = sizeof(self_ip);
        if (getsockname(socket_tcp_serveur, (struct sockaddr *)&self_ip, &self_ip_length) < 0) // on récupère l'adresse
        {
            perror("main:getsockname");
            goto exit;
        }
        char *adresse_ip_string = malloc(sizeof(char) * INET6_ADDRSTRLEN); // on affiche l'adresse (pour le debug)
        inet_ntop(AF_INET6, &self_ip, adresse_ip_string, INET6_ADDRSTRLEN);
        printf("adresse ip : %s, port : %i\n", adresse_ip_string, self_ip.sin6_port);

        msg.IP = self_ip; // on envoie un sockaddr_in6 de ce pair
        msg.PORT = self_ip.sin6_port;
        // TODO : Jalon 3, sécuriser les communications

        char *buf = malloc(sizeof(msg.CODE) + sizeof(msg.ID) + sizeof(msg.IP) + sizeof(msg.PORT));
        int size = messageToBuf(msg, buf);

        int si = send(socket_tcp, buf, size, 0); // envoie du message de code4
        if(si < 0)
        {
            perror("main:send tcp");
        }

        int sock_client = accept(socket_tcp_serveur, NULL, NULL);
        char *recv_msg_5 = malloc(sizeof(char) * BUFSIZE); // pour le moment permet de debug, à convertir en struct message
        recv(sock_client, recv_msg_5, BUFSIZE, 0);
        printf("reçu à la fin : %s\n", recv_msg_5);

        // TODO : mettre en place les threads

        // TODO : free() et close() les bons pointeurs
        close(sock_client);
        close(socket_tcp_serveur);
        free(adresse_ip_string);
        free(recv_msg_5);
        free(buf);

    // -------------------------------------------DEBUG-------------------------------------------
    }

    exit :
        close(socket_encheres);
        close(socket_liaison);
        close(socket_tcp);
        close(socket_udp_send);

        return 0;
}
