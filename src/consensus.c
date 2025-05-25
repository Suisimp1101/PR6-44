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
#include "struct_enchere.h"
#include "thread.h"

#include "debug.h"

int max_send_size = 1450; //MTU Ã  1280

void validated_message(char *message,struct enchere_list *enchere_list){
    struct message code2 = buf_to_message(message);
    struct message mess = buf_to_message(code2.MESS);
    struct enchere *ench = search_enchere(enchere_list, mess.NUMV);
    if(mess.CODE == 10){
        atomic_store(&ench->STOP, 1);
        pthread_join((*ench).thread, NULL);
        atomic_store(&ench->STOP, 0);
        ThreadArgs* args = malloc(sizeof(ThreadArgs));
        if (!args) {
            perror("malloc");
        }
        args->numv = ench->NUMV;
        args->prix = ench->PRIX;
        args->stop = ench->STOP;
        args->idsuper = ench->ID_superviseur; 
        args->id = ench->ID;
        (*ench).thread = init_wait_T3_thread(args); 
        //TODO : Changer la valeur du prix
    }else if(mess.CODE == 12){
        printf("La vente %d est terminée : le gagnant est l'utilisateur %d à %d$\n",mess.NUMV,mess.ID,mess.PRIX);
        //TODO : Finir l'enchère
    }
}

int send_code2(int socket, u_int16_t id, char *message, u_int8_t lmess, size_t slen , unsigned char *signature, int nb_validations, struct peer_sign_list *list, struct in6_addr adresse_encheres,u_int16_t port_encheres)
{
    struct message msg = get_message(2, id, lmess, slen, message, (char *)signature, NULL, 0, NULL, 0, 0, nb_validations);
    size_t length;
    int nb_validations_message = 3;
    length = sizeof_buffer(2)  + sizeof_peersign()*3;
    char *buffer = malloc(length);
    memset(buffer, 0, length);
    int size = message_to_buf(msg, buffer); // on copie le message dans le buffer
    struct peer_sign_list *tmplist = list;
    size = sizeof_buffer(2);
    for(int i=0;i<3;i++){
        if (tmplist == NULL){break;}
        struct peer_sign q = tmplist->peer;
        printf("SIGN : id : %i, lsig : %i\n", q.ID, q.SLEN);
        peersign_to_buf(q, buffer+size);
        size += sizeof_peersign();
        tmplist = tmplist->next;
    }
    struct sockaddr_in6 adr = get_group_address_in6addr(adresse_encheres,port_encheres);
    int sent = sendto(socket, buffer, length, 0, (struct sockaddr *)&adr, sizeof(struct sockaddr_in6)); // on envoie le tout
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

int read_consensus(int reading_sock, u_int16_t id, struct peer_info_list *peer_list , char *message, size_t len,  char *pubkey_str){
    struct message code2 = buf_to_message(message);
    int tmp_nb = 0;
    int validations = 0;
    if(id == code2.ID)
    {
        if(verify(key_to_evp(pubkey_str,len), code2.MESS, code2.LMESS, (char *)code2.SIG, code2.LSIG)==1) validations++;
        printf("OK1\n");
    }
    else
    {
        struct peer_info *search = peerinfo_by_id(peer_list, code2.ID);
        if(verify(key_to_evp(search->CLE, len), code2.MESS, code2.LMESS, (char *)code2.SIG, code2.LSIG)==1){
            validations++;
        }
        printf("OK2\n");
    }
    
    tmp_nb++;
    for(int i=0;i<3;i++){
        // printf("1 : %i\n", i);
        if(i==code2.NB){
            break;
        }
        // printf("2 : %i\n", i);
        struct peer_sign peer = buf_to_peersign(message+i*(sizeof_peersign())+sizeof_buffer(2));
        // printf("3 : %i\n", i);
        struct peer_info *search = peerinfo_by_id(peer_list, peer.ID);
        // printf("PEERID : %i, ID : %i\n", peer.ID, id);
        if(peer.ID == id)
        {
            if(verify(key_to_evp(pubkey_str,len), code2.MESS, code2.LMESS, (char *)peer.SIGNATURE, peer.SLEN)==1)
                validations++;
            // printf("OK3\n");
        }
        else
        {
            // printf("4 : %i\n", i);
            EVP_PKEY *x = key_to_evp(search->CLE, len);
            // printf("5 : %i\n", i);
            // fwrite(search->CLE, 1, len, stdout);
            fflush(stdout);
            if(verify(x, code2.MESS, code2.LMESS, (char *)peer.SIGNATURE, peer.SLEN)==1){ // on verif code2 + concat
                validations++;
                printf("validation : %i\n", validations);
            }
            // printf("6 : %i\n", i);
        }
        tmp_nb++;
    }
    while(tmp_nb < code2.NB+1){
        int ret = read_select(reading_sock, T1);
        if(ret==-1){
            perror("read_consensus:select");
        }else if(ret>0){
            char *message20 = malloc(1400);
            memset(message20, 0, 1400);
            ssize_t n = recv(reading_sock, message20, 1400, 0);
            if (n < 0) { perror("recvfrom"); }
            struct message code20 = buf_to_message(message);
            for(int i=0;i<code20.NB;i++){
                struct peer_sign peer = buf_to_peersign(message20+i*(sizeof_peersign()));
                struct peer_info *search = peerinfo_by_id(peer_list, peer.ID);
                if(id == peer.ID)
                {
                    if(verify(key_to_evp(pubkey_str,len), code2.MESS, code2.LMESS, (char *)peer.SIGNATURE, peer.SLEN)==1)
                        validations++;
                }
                else
                {
                    if(verify(key_to_evp(search->CLE, len), code2.MESS, code2.LMESS, (char *)peer.SIGNATURE, peer.SLEN)==1){
                        validations++;
                    }
                }
                tmp_nb++;
            }
            free(message20);
        }
    }
    printf("VALIDATION : %i\n", validations);
    return(validations==(code2.NB+1));
}