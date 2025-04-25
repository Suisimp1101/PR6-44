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

        int sock_serv;
        if((sock_serv = connect(socket_tcp, (struct sockaddr *)&new_peer, sizeof(new_peer))) < 0)
        {
            perror("main:connect");
            goto exit; // à changer par revenir à l'écoute
        }

        // TODO : formatage de message
        struct message msg;
        memset(&msg, 0, sizeof(msg));
        msg.CODE = 4;
        msg.ID = nb_peer; // à changer par le nombre de pairs déjà présents dans le groupe d'enchères
        nb_peer++; // on augmente de 1 le nombre de pairs dans le groupe d'enchères 
        msg.IP = new_peer; // à changer par une vraie adresse et pas un sockaddr_in6
        msg.PORT = PORT_PERSO;
        // TODO : Jalon 3, sécuriser les communications
        msg.CLE = malloc(113);
        memset(msg.CLE, '\0', 113);

        int si = send(socket_tcp, &msg, sizeof(msg), 0); // TODO : changer le send &msg par l'appel de fonction de messageToBuf
        if(si < 0)
        {
            perror("main:send tcp");
        }
    }

    exit :
        close(socket_encheres);
        close(socket_liaison);
        close(socket_tcp);
        close(socket_udp_send);

        return 0;
}
