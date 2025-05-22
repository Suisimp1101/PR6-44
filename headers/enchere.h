#ifndef ENCHERE_H
#define ENCHERE_H

#include <sys/types.h>

#define T3 30 // durée d'attente avant de relancer / conclure l'enchère

struct enchere
{
    u_int16_t ID;           //identifiant du superviseur
    u_int32_t NUMV;         //numéro de vente
    u_int32_t PRIX;         //prix actuel
};

struct enchere_list
{
    struct enchere enchere;     //enchère actuelle
    struct enchere_list *next;  //enchères suivantes
};

int start_auction(int sock_udp_send, u_int16_t id, u_int16_t *cpt, u_int32_t prix, struct enchere_list **list);
int outbid(int sock_udp_send, u_int16_t id, u_int32_t numv, u_int32_t prix);
struct message get_code8(struct enchere enchere);
struct message get_code9(u_int16_t id, u_int32_t numv, u_int32_t prix);

// fonctions sur struct enchere
u_int32_t get_numv(u_int16_t id, u_int16_t cpt);
struct enchere get_auction(u_int16_t id, u_int32_t numv, u_int32_t prix);
void print_enchere(struct enchere enchere); 

//fonctions sur struct enchere list
struct enchere_list *add_enchere(struct enchere_list *list, struct enchere enchere);
struct enchere_list *remove_enchere(struct enchere_list *list, u_int32_t numv);
void print_enchere_list(struct enchere_list *list); 
int exists(struct enchere_list *list, u_int32_t numv);
void free_enchere_list(struct enchere_list *list);  

#endif