#ifndef ENCHERE_H
#define ENCHERE_H

#include <sys/types.h>

#define T3 30 // durée d'attente avant de relancer / conclure l'enchère

struct enchere
{
    u_int16_t ID;           //identifiant de l'utilisateur
    u_int16_t ID_superviseur;   //identifiant du superviseur
    u_int32_t NUMV;         //numéro de vente
    u_int32_t PRIX;         //prix actuel
};

struct enchere_list
{
    struct enchere enchere;     //enchère actuelle
    struct enchere_list *next;  //enchères suivantes
};

int start_auction(int sock_udp_send, u_int16_t id, u_int16_t *cpt, u_int32_t prix, struct enchere_list **list, struct in6_addr adresse, u_int16_t port);
int outbid(int sock_udp_send, u_int16_t id, u_int32_t numv, u_int32_t prix, struct in6_addr adresse, u_int16_t port);
struct message get_code8(struct enchere enchere);
void recv_code8(struct enchere_list *list, struct enchere enchere);
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix);
//TODO: ajouter recv_code9
struct message get_code10(u_int16_t id, u_int32_t numv, u_int32_t prix);
void recv_code10(struct enchere_list *list, struct enchere enchere);

int send_code81(int socket, struct enchere_list *enchere_list);
void recv_code81(int socket, struct enchere_list **list);

// fonctions sur struct enchere
u_int32_t get_numv(u_int16_t id, u_int16_t cpt);
struct enchere get_auction(u_int16_t id, u_int16_t id_s, u_int32_t numv, u_int32_t prix);
size_t sizeof_enchere();
int enchere_to_buf(struct enchere auction, char *buffer);
struct enchere buf_to_enchere(char *buffer);
void print_enchere(struct enchere enchere);

//fonctions sur struct enchere list
struct enchere_list *add_enchere(struct enchere_list *list, struct enchere enchere);
struct enchere_list *remove_enchere(struct enchere_list *list, u_int32_t numv);
void print_enchere_list(struct enchere_list *list); 
int exists(struct enchere_list *list, u_int32_t numv);
void free_enchere_list(struct enchere_list *list);
size_t sizeof_enchere_list(struct enchere_list *list);
int enchere_list_to_buf(struct enchere_list *list, char *buffer);
struct enchere_list *buf_to_enchere_list(char *buffer, int nb);
struct enchere_list *concat_enchere_list(struct enchere_list *list1, struct enchere_list *list2);
struct enchere_list *recv_enchere_list(int socket, u_int32_t nb);

#endif