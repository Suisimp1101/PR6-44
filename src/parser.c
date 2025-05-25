#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <pthread.h>

#include "enchere.h"
#include "parser.h"
#include "struct_enchere.h"
#include "util.h" 

/**
 * Parser de l'entrée de l'utilisateur.
 * @returns un entier en fonction de l'entrée reçue
 */
int parse_input(char *buffer)   //lit les entrées dans le terminal
{
    if(strcmp(buffer,"commencer\n") == 0) {
        return 1;   // débute une enchère
    }else if(strcmp(buffer,"surrencherir\n") == 0){
        return 2;   // surrenchérir
    }else if(strcmp(buffer,"quitter\n") == 0 || feof(stdin)){
        return 3;   //quitter une enchère
    }else if(strcmp(buffer, "afficher\n") == 0){
        return 4;
    }else{
        return -1;
    }

}

/**
 * Fonction qui traite l'entrée de l'utilisateur en fonction de l'entier renvoyé par le parser
 */
void treat_parse(int res, int sock_udp_send, u_int16_t id, u_int16_t *cpt, struct enchere_list **list, struct in6_addr adresse_enchere, u_int16_t port, volatile int *sig, EVP_PKEY *pkey, pthread_mutex_t *sig_lock)
{
    u_int32_t prix;
    u_int32_t numv;
    switch (res)
    {
    case 1:         //Débuter une enchere   
        prix = ask_price();
        if((int)prix == -1){
            printf("retour en arrière\n");      //debug
            break;
        }
        int auction = start_auction(sock_udp_send, id, cpt, prix, list, adresse_enchere, port);
        if(auction == -1){
            perror("start_auction");
        }
        break;

    case 2:         //surrenchérir
        prix = ask_price();    
        if((int)prix == -1){         //si l'utilsateur entre "retour"
            printf("retour en arrière\n");      //debug
            break;
        }
        numv = ask_numv(*list);
        if((int)numv == -1){
            printf("retour en arrière\n");      //debug
            treat_parse(2, sock_udp_send, id, cpt, list, adresse_enchere, port, sig, pkey, sig_lock);
            break;
        }
        int bid = outbid(sock_udp_send, id, numv, prix, adresse_enchere, port);
        if(bid == -1){
            perror("outbid");
        }
        int select = select_code10(sock_udp_send, list, id, numv, prix, adresse_enchere, port, pkey);
        break;

    case 3:
        pthread_mutex_lock(sig_lock);
        *sig = 0;
        pthread_mutex_unlock(sig_lock);
        if(send_code13(sock_udp_send, id, adresse_enchere, port) < 0) perror("treat_parser:send_code13");
        break;

    case 4:         //afficher la liste des enchères
        print_enchere_list(*list);
        break;

    default:
        //Renvoyer un message d'erreur pour dire que l'input ne fait pas partie des commandes
        printf("La commande n'a pas été reconnue\n");
        break;
    }
}

u_int32_t ask_price()
{
    char *adr_input;
    char bufferInput[100]; 
    u_int32_t prix;

    printf("Saisissez un prix pour l'enchère:\n");
    fgets(bufferInput, 100, stdin);
    if(strcmp(bufferInput, "retour\n") == 0)
    {
        return -1;
    }
    prix = strtoul(bufferInput, &adr_input, 10);
    while(bufferInput[0] == '-' || strcmp(adr_input, "\n") != 0 || prix == 0)       //Vérifie que le prix entré par l'utilisateur est valable
    {       
        printf("Veuillez saisir un nombre correct!\n");
        fgets(bufferInput, 100, stdin);
        if(strcmp(bufferInput, "retour\n") == 0)
        {
            return -1;
        }
        prix = (u_int32_t) strtoul(bufferInput, &adr_input, 10);
    }
    printf("prix : %i\n", prix);
    return prix;
}

u_int32_t ask_numv(struct enchere_list *list)
{
    char *adr_input;
    char bufferInput[100]; 

    printf("Saisissez le numéro de vente de l'enchère:\n");     //Vérifie que le numv saisi par l'utilisateur existe bien
    fgets(bufferInput, 100, stdin);
    if(strcmp(bufferInput, "retour\n") == 0)
    {
        return -1;
    }
    u_int32_t numv = (u_int32_t) strtoul(bufferInput, &adr_input, 10);
    while(!exists(list, numv)){
        printf("Veuillez saisir un numéro de vente correct!\n");
        fgets(bufferInput, 100, stdin);
        if(strcmp(bufferInput, "retour\n") == 0)
        {
            return -1;
        }
        numv = (u_int32_t) strtoul(bufferInput, &adr_input, 10);
    }
    return numv;
}