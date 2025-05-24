#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <openssl/ssl.h>

#include "liaison.h"
#include "util.h"
#include "message.h"
#include "peer_info.h"
#include "enchere.h"
#include "struct_enchere.h"
#include "tls_communication.h"

#include "debug.h"

/**
 * fonction qui multidiffuse sur l’adresse liaison
 * une demande pour rejoindre le système d’enchères
 * 
 * met à jour id, nb_peer, peer_list, adresse_encheres, port_encheres se trouvant dans le fichier main
 * 
 * @returns 1 si on reçoit une réponse d'un pair du système d'enchères, et 0 sinon
 */
int join_auction(struct sockaddr_in6 self_ip, int *id, int *nb_peer, struct peer_info_list **peer_list, struct in6_addr *adr_encheres, u_int16_t *port_encheres, char public_key[113], struct enchere_list **enchere_list)
{
    int sock_udp = socket(PF_INET6, SOCK_DGRAM, 0);
    struct sockaddr_in6 adrsend = get_group_address(ADRESSE_LIAISON, PORT_LIAISON);
    struct message code3 = get_message(3, 0, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 0); // contient que 3 (les autres paramètres seront ignorés)
    for (int i = 0; i < 3; i++)
    {
        send_message(sock_udp, code3, &adrsend);
        int ret = read_select(sock_udp, T2);
        if (ret == -1)
            perror("join_auction:select"); // en cas d'erreur on renvoie une demande
        else if (ret > 0)
        {
            struct message code4 = recv_message(sock_udp, 4, NULL, NULL); // on convertit les données en un struct message
            struct sockaddr_in6 code4_ip = get_sockaddr(code4.IP, code4.PORT);
            int client_tcp = socket(PF_INET6, SOCK_STREAM, 0); // initialisation du socket client (étape 4 du b)
            if(connect(client_tcp, (struct sockaddr *)&code4_ip, sizeof(code4_ip)) < 0)
                perror("join_auction:connect");

            SSL_CTX *ctx;
            SSL *ssl = init_client_TLS(client_tcp, &ctx);

            struct message code5 = get_message(5, code4.ID+1, 0, 0, NULL, NULL, &(self_ip.sin6_addr), self_ip.sin6_port, public_key, 0, 0, 0);
            send_message_TLS(ssl, code5);

            struct message code50_51 = recv_code50_51(ssl);
            if(code50_51.CODE == 50)
                *id = code5.ID;
            else
                *id = code50_51.ID;

            struct message code7 = recv_message_TLS(ssl, 7);
            *peer_list = recv_peerinfo_list(ssl, code7.NB);
            *nb_peer = code7.NB+1;

            *adr_encheres = code7.IP;
            *port_encheres = code7.PORT;

            recv_code81(ssl, enchere_list);

            free_TLS(client_tcp, ssl, ctx);
            return 1;
        }
    }
    struct sockaddr_in6 encheres = get_sockaddr_from_string(ADRESSE_ENCHERES, PORT_ENCHERES);
    *adr_encheres = encheres.sin6_addr;
    *port_encheres = encheres.sin6_port;
    return 0;
}

/**
 * @returns le message de code 50 ou 51 en fonction du code5 reçu (ce message est envoyé depuis le pair faisant parti du système)
 */
struct message get_code50_51(struct message *code5, struct peer_info_list *peer_list, int id)
{
    int code50_51 = 50;
    int code50_51_id = 0;
    if(!available_id(peer_list, code5->ID) || id == code5->ID)
    {
        code50_51 = 51;
        code50_51_id = get_available_id(peer_list, id);
        code5->ID = code50_51_id;
    }
    return get_message(code50_51, code50_51_id, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 0);
}

/**
 * On récupère d'abord le champs CODE du message reçu, s'il s'agit 50 alors on renvoit directement le message, sinon on recv l'id aussi
 * 
 * @returns le message de code 50 ou 51 en fonction de ce que le serveur tcp nous envoie
 */
struct message recv_code50_51(SSL *ssl)
{
    size_t size50 = sizeof_buffer(50);
    char *code50_51_buf = malloc(size50);
    memset(code50_51_buf, 0, size50);

    SSL_read(ssl, code50_51_buf, size50);
    struct message code50 = buf_to_message(code50_51_buf);
    if(code50.CODE == 50)
        return code50;
    SSL_read(ssl, code50_51_buf+size50, sizeof(code50.ID));
    struct message code51 = buf_to_message(code50_51_buf);
    free(code50_51_buf);
    return code51;
}

/**
 * Envoie le code 7 dans le socket donné (le code 7 n'est envoyé qu'en TCP/TLS)
 * 
 * @returns le nombre d'octets envoyés
 */
int send_code7(SSL *ssl, u_int16_t id, struct in6_addr encheres_ip, u_int16_t encheres_port, u_int32_t nb, struct in6_addr q_ip, u_int16_t q_port, char *cle, struct peer_info_list *list)
{
    struct message msg = get_message(7, id, 0, 0, NULL, NULL, &encheres_ip, encheres_port, NULL, 0, 0, nb); // on initialise le message de code 7 (avec les ip et port de encheres)
    struct peer_info q = get_peer_info(id, q_ip, q_port, cle); // on récupère les infos de Q (à concaténer)
    size_t length = sizeof_buffer(7) + sizeof_peerinfo() + sizeof_peerinfo_list(list);
    char *buffer = malloc(length); // on alloue l'espace nécessaire (code7 + Q + list)
    memset(buffer, 0, length);
    int size = message_to_buf(msg, buffer); // on copie le message dans le buffer
    size += peerinfo_to_buf(q, buffer+size); // on copie Q dans le buffer
    size += peerinfo_list_to_buf(list, buffer+size); // on copie la liste dans le buffer
    int sent = SSL_write(ssl, buffer, size); // on envoie le tout
    free(buffer);
    return sent;
}

/**
 * Reçoit le message de code 7
 * 
 * @returns la liste d'info de pairs
 */
struct peer_info_list *recv_peerinfo_list(SSL *ssl, u_int32_t nb)
{
    struct peer_info_list *list = NULL;
    int size = sizeof_peerinfo() * nb;
    int read = 0;
    char *buffer_of_list = malloc(size); // on alloue un buffer qui récupèrera les infos concaténées après le message
    while(read < size)
    {
        int ret = SSL_read(ssl, buffer_of_list, size);
        if(ret < 0)
        {
            perror("recv_peerinfo_list:SSL_read");
            return NULL;
        }
        else read += ret;
    }
    list = concat_peer_info_list(list, buf_to_peerinfo_list(buffer_of_list, nb)); // on ajoute récupère tous les éléments de la liste (infos concaténées)
    free(buffer_of_list);
    return list;
}
