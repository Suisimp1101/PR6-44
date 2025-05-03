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
struct peer_info_list *peer_list = NULL;    // liste des infos des autres pairs dans l'enchère (on l'initialise vide)

int main()
{
    socket_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);

    int can_join_auction = join_auction(socket_udp_send, &id);
    printf("retour de join auction : %i\n", can_join_auction); // DEBUG
    if(!can_join_auction)
    {
        id = 0;
        nb_peer = 1;
        socket_encheres = join_group(ADRESSE_ENCHERES, PORT_ENCHERES); // TODO : mise en place du système d'enchères
        socket_liaison = join_group(ADRESSE_LIAISON, PORT_LIAISON);

        struct sockaddr_in6 new_peer;
        socklen_t new_peer_length = sizeof(new_peer);

        int size = sizeof_buffer(3); // taille de l'espace à allouer pour le message de code 3
        char *code3_buf = malloc(size);
        memset(code3_buf, 0, size);

        recvfrom(socket_liaison, code3_buf, size, 0, (struct sockaddr *)&new_peer, &new_peer_length);
        struct message code3 = buf_to_message(code3_buf);

        free(code3_buf);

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

        /*
        // DEBUG affiche l'adresse du socket tcp
        char *adresse_ip_string = malloc(sizeof(char) * INET6_ADDRSTRLEN); // on affiche l'adresse (pour le debug)
        inet_ntop(AF_INET6, &self_ip, adresse_ip_string, INET6_ADDRSTRLEN);
        printf("adresse ip : %s, port : %i\n", adresse_ip_string, ntohs(self_ip.sin6_port));
        // free(adresse_ip_string);
        */

        struct message code4 = get_message(4, id, 0, 0, NULL, NULL, &self_ip.sin6_addr, self_ip.sin6_port, NULL, 0, 0, 0);
        char *code4_buf = malloc(sizeof_buffer(4));
        size = message_to_buf(code4, code4_buf);
        int sent = send(client_tcp, code4_buf, size, 0); // envoie du message de code4
        free(code4_buf);
        if(sent < 0) perror("main:send tcp");

        int sock_client = accept(server_tcp, NULL, NULL);
        if (sock_client < 0)
        {
            perror("main:accept");
            goto exit;
        }
        size = sizeof_buffer(5);
        char *code5_buf = malloc(size); // pour le moment permet de debug, à convertir en struct message
        int received = recv(sock_client, code5_buf, size, 0);
        if(received < 0)
            perror("main:recv");

        struct message code5 = buf_to_message(code5_buf);
        free(code5_buf);
        if(code5.ID == nb_peer)
        {
            struct message code50 = get_message(50, 0, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 0);
            char *code50_buf = malloc(sizeof_buffer(50));
            size = message_to_buf(code50, code50_buf);
            send(sock_client, code50_buf, size, 0);
            free(code50_buf);
        }
        else
        {
            struct message code51 = get_message(51, nb_peer, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 0);
            char *code51_buf = malloc(sizeof_buffer(51));
            size = message_to_buf(code51, code51_buf);
            send(sock_client, code51_buf, size, 0);
            free(code51_buf);
            code5.ID = nb_peer;
        }

        struct message code6 = get_message(6, code5.ID, 0, 0, NULL, NULL, &(code5.IP), code5.PORT, NULL, 0, 0, 0); // TODO : Ajouter les clés (Jalon 3)
        size = send_to_list(code6, peer_list);
        if(size > 0)
        {
            printf("ERREUR : %i / %i messages envoyés\n", nb_peer-1-size, nb_peer-1);
        }
        /* ------------------------------------------------DEBUG------------------------------------------------*/
        struct message code7 = get_message(7, id, 0, 0, NULL, NULL, &(self_ip.sin6_addr), self_ip.sin6_port,  NULL, 0, 0, nb_peer);
        size_t size_info = sizeof_peerinfo_list(peer_list);
        char *code7_buf = malloc(sizeof_buffer(7) + size_info);
        size = message_to_buf(code7, code7_buf);
        size += peerinfo_list_to_buf(peer_list, code7_buf+size);
        send(sock_client, code7_buf, size, 0);
        print_peerinfo_list(peer_list);

        /* ------------------------------------------------DEBUG------------------------------------------------*/
        // TODO : mettre en place les threads

        // TODO : free() et close() les bons pointeurs
        close(sock_client);
        close(server_tcp);
        close(client_tcp);
    }

    exit :
        close(socket_encheres);
        close(socket_liaison);
        close(socket_udp_send);

        return 0;
}
