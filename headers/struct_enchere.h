#ifndef STRUCT_ENCHERE_H
#define STRUCT_ENCHERE_H

#include <sys/types.h>
#include <openssl/ssl.h>
#include <stdatomic.h>

struct enchere
{
    u_int16_t ID;           //identifiant de l'utilisateur
    u_int16_t ID_superviseur;   //identifiant du superviseur
    u_int32_t NUMV;         //numéro de vente
    u_int32_t PRIX;         //prix actuel
    atomic_int STOP;        // signale l'arrêt du thread wait_T3_thread
    pthread_t thread;       //thread wait_T3_thread
};

struct enchere_list
{
    struct enchere enchere;     //enchère actuelle
    struct enchere_list *next;  //enchères suivantes
};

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
struct enchere_list *update_enchere(struct enchere_list *list_enchere, struct enchere enchere);
void print_enchere_list(struct enchere_list *list); 
struct enchere *search_enchere(struct enchere_list *list, u_int32_t numv);
int exists(struct enchere_list *list, u_int32_t numv);
u_int16_t get_ID_superviseur(struct enchere_list *list, u_int32_t numv);
void free_enchere_list(struct enchere_list *list);
size_t sizeof_enchere_list(struct enchere_list *list);
int enchere_list_to_buf(struct enchere_list *list, char *buffer);
struct enchere_list *buf_to_enchere_list(char *buffer, int nb);
struct enchere_list *concat_enchere_list(struct enchere_list *list1, struct enchere_list *list2);
struct enchere_list *recv_enchere_list(SSL *ssl, u_int32_t nb);

#endif
