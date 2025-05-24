#include <arpa/inet.h>
#include <sys/types.h>
#include <openssl/evp.h>
#include <unistd.h>
#include <string.h>

#include "consensus.h"
#include "util.h"
#include "peer_sign.h"
#include "peer_info.h"
#include "key.h"

int max_send_size = 1400; //MTU Ã  1280

int send_code2(int socket, u_int16_t id, char *message, u_int8_t lmess, size_t slen , unsigned char *signature, int nb_validations, struct peer_sign_list *list, struct in6_addr adresse_encheres,u_int16_t port_encheres)
{
    struct message msg = get_message(2, id, lmess, slen, message, (char *)signature, NULL, 0, NULL, 0, 0, nb_validations);
    size_t length;
    int nb_validations_message;
    if (nb_validations>3){
        nb_validations_message = 3;
        length = sizeof_buffer(2)  + sizeof_peersign()*3;
    }else{
        nb_validations_message = nb_validations;
        length = sizeof_buffer(2)  + sizeof_peersign()*nb_validations;
    }
    char *buffer = malloc(length);
    memset(buffer, 0, length);
    int size = message_to_buf(msg, buffer); // on copie le message dans le buffer
    struct peer_sign_list *tmplist = list;
    for(int i=0;i<3;i++){
        if (tmplist == NULL){break;}
        struct peer_sign q = tmplist->peer;
        size += peersign_to_buf(q, buffer+size);
        tmplist = tmplist->next;
    }
    struct sockaddr_in6 adr = get_group_address_in6addr(adresse_encheres,port_encheres);
    int sent = sendto(socket, buffer, size, 0, (struct sockaddr *)&adr, sizeof(struct sockaddr_in6)); // on envoie le tout
    if(nb_validations>3){
        send_code20(socket, id ,message ,slen ,signature ,nb_validations ,tmplist , nb_validations_message, adresse_encheres, port_encheres);
    }
    free_sign_list(tmplist);
    free(buffer);
    return sent;
}

int send_code20(int socket, u_int16_t id, char *message, size_t slen , unsigned char *signature, int nb_validations, struct peer_sign_list *list, int nb_v, struct in6_addr adresse_encheres, u_int16_t port_encheres)
{
    size_t length = sizeof_buffer(20);
    int nb_validations_message = 0;
    while((int)(length+ sizeof_peersign()) <= max_send_size && nb_validations_message<(nb_validations-nb_v)){
        nb_validations_message++;
        length = length  + sizeof_peersign();
    }
    struct message msg = get_message(20, id, 0, 0, NULL, NULL, NULL, 0, NULL, 0, 0, nb_validations_message);
    char *buffer = malloc(length);
    memset(buffer, 0, length);
    int size = message_to_buf(msg, buffer); // on copie le message dans le buffer
    struct peer_sign_list *tmplist = list;
    for(int i=0;i<nb_validations_message;i++){
        if (tmplist == NULL){break;}
        struct peer_sign q = tmplist -> peer;
        size += peersign_to_buf(q, buffer+size);
        tmplist = tmplist -> next;
    }
    struct sockaddr_in6 adr = get_group_address_in6addr(adresse_encheres,port_encheres);
    int sent = sendto(socket, buffer, size, 0, (struct sockaddr *)&adr, sizeof(struct sockaddr_in6)); // on envoie le tout
    if((nb_v+nb_validations_message)<nb_validations){
        send_code20(socket, id ,message ,slen ,signature ,nb_validations ,tmplist , nb_v+nb_validations_message, adresse_encheres, port_encheres);
    }
    free(buffer);
    return sent;
}

int read_consensus(int reading_sock, struct peer_info_list *peer_list , char *message, size_t len){
    int ret = read_select(reading_sock, T1);
    if (ret == -1)
        perror("listening_on_validations_thread:select"); // en cas d'erreur on renvoie une demande
    else if (ret > 0){
        struct message code2 = recv_message(reading_sock, 2, NULL, NULL);
        int tmp_nb = 0;
        while(tmp_nb < code2.NB){
            int ret = read_select(reading_sock, T1); //Vérifier quoi mettre 
            if (ret == -1)
                perror("listening_on_validations_thread:select"); // en cas d'erreur on renvoie une demande
            else if (ret > 0){
                struct message code20 = recv_message(reading_sock, 20, NULL, NULL);
                char buffer[sizeof_peersign()];
                for(int i=0;i<code20.NB;i++){
                    ssize_t n = recv(reading_sock,buffer,sizeof_peersign(),0);
                    if (n < 0) {
                        perror("recv");
                        break;
                    }
                    struct peer_sign peer = buf_to_peersign(buffer);
                    struct peer_info *search = peerinfo_by_id(peer_list, peer.ID);
                    if(verify(key_to_evp(search->CLE, len), message, strlen(message), (char *)peer.SIGNATURE, peer.SLEN)==1){
                        tmp_nb++;
                    }
                }
            }
        }
        return tmp_nb == code2.NB;
    }
    return 1;
}