#include <arpa/inet.h>
#include <pthread.h>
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
#include "thread.h"

#include "message.h"
#include "peer_info.h"

#include "debug.h"

int id = 0;                 // id du pair
int nb_peer = 1;            // nombre de pairs dans le groupe d'enchères
struct peer_info_list *peer_list = NULL;    // liste des infos des autres pairs dans l'enchère (on l'initialise vide)

struct sockaddr_in6 self_ip; // le sockaddr_in6 de notre server tcp (= adresse perso)

volatile int sig = 1; // signale si le thread doit continuer de tourner

struct in6_addr adresse_encheres;
u_int16_t port_encheres;

/**
 * Thread représentant le serveur tcp d'un pair
 * args : sock_tcp_server déjà initialisé
 */
void *server_tcp_thread(void *args)
{
    int sock_tcp_server = *((int *)args);
    while(sig)
    {
        int sock_new_peer = accept(sock_tcp_server, NULL, NULL);
        if(sock_new_peer < 0)
        {
            perror("server_tcp_thread:accept");
            continue;
        }
        
        struct message code5_6 = recv_message(sock_new_peer, 5, NULL, NULL); // la taille du message de code 5 est égale à celle du message de code 6
        if(code5_6.CODE == 5)
        {
            struct message code50_51 = send_code50_51(&code5_6, peer_list, id); // on récupère le msg de code 50 ou 51 en fonction de code5
            send_message(sock_new_peer, code50_51, NULL);

            struct message code6 = get_message(6, code5_6.ID, 0, 0, NULL, NULL, &(code5_6.IP), code5_6.PORT, NULL, 0, 0, 0); // TODO : Ajouter les clés (Jalon 3)
            int size = send_to_list(code6, peer_list); // on envoie un message de code 6 à tous les pairs faisant partie du système d'enchères (pour ajouter le pair dans leur liste)
            if(size > 0)
                printf("server_tcp_thread:send_to_list: %i / %i messages envoyés\n", nb_peer-size-1, nb_peer-1);

            int sent = send_code7(sock_new_peer, id, adresse_encheres, port_encheres, nb_peer, self_ip.sin6_addr, self_ip.sin6_port, NULL, peer_list);
            if (sent < 0) printf("Erreur d'envoi du code 7");
            // TODO : Ajouter les clés (Jalon 3)
        }
        shutdown(sock_new_peer, SHUT_RDWR);
        close(sock_new_peer);
        peer_list = add_peer_info(peer_list, get_peer_info_from_msg(code5_6)); // on ajoute le nouveau pair dans notre liste (qu'on reçoive un code 5 ou 6)
        nb_peer++; // on augmente le nombre de pairs actuellement dans le système
    }
    shutdown(sock_tcp_server, SHUT_RDWR);
    close(sock_tcp_server);
    return NULL;
}

/**
 * Thread lisant en continu sur l'adresse liaison
 */
void *listening_on_liaison_thread(void *args)
{
    int reading_sock = join_group(ADRESSE_LIAISON, PORT_LIAISON);
    int sock_udp_send = socket(PF_INET6, SOCK_DGRAM, 0);

    while(sig)
    {
        struct sockaddr_in6 new_peer;
        memset(&new_peer, 0, sizeof(new_peer));
        socklen_t new_peer_length = sizeof(new_peer);
        struct message code3 = recv_message(reading_sock, 3, &new_peer, &new_peer_length);
        if(code3.CODE != 3)
            continue;
        struct message code4 = get_message(4, id, 0, 0, NULL, NULL, &self_ip.sin6_addr, self_ip.sin6_port, NULL, 0, 0, 0);
        send_message(sock_udp_send, code4, &new_peer);
    }

    close(sock_udp_send);
    close(reading_sock);
    return NULL;
}

int main()
{
    int server_tcp = init_tcp_server(0); // on le close dans son thread
    self_ip = init_self_ip(server_tcp);
    // print_peerinfo(get_peer_info(0, self_ip.sin6_addr, self_ip.sin6_port, NULL)); // DEBUG affiche sa propre ip
    pthread_t serv_tcp = init_server_tcp_thread(&server_tcp);
    join_auction(self_ip, &id, &nb_peer, &peer_list, &adresse_encheres, &port_encheres);
    pthread_t read_liaison = init_listening_on_liaison_thread();
    // TODO : faire en sorte qu'on récupère l'adresse enchère récupérée dans le message de code 7 (lors du join)

    //---------------DEBUG---------------//
    // permet d'afficher quand on peut rejoindre le système d'enchères, puis affiche tous les pairs enregistrés toutes les 5 secondes
    printf("c'est bon\n");
    while(sig) // tous les while(sig) ne sont pour le moment pas fonctionnel
    // TODO : mettre en place un système qui met sig = 0, qui libère les ressources et arrête le programme
    {
        sleep(5);
        print_peerinfo_list(peer_list);
        printf("id : %i, nb_peer : %i\n", id, nb_peer);
    }
    //---------------DEBUG---------------//
    // TODO : gérer le signal SIGINT pour qu'il exécute le code suivant et faire en sorte que les threads se stoppent
    // TODO : SIGINT nous fait quitter toutes les listes
    //exit :
        sig = 0;
        pthread_join(serv_tcp, NULL);
        pthread_join(read_liaison, NULL);
        free_list(peer_list);
        return 0;
}
