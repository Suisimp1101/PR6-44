#ifndef THREAD_H
#define THREAD_H

#include <pthread.h>
#include <stdatomic.h>

typedef struct {
    u_int32_t numv;
    u_int32_t prix;
    atomic_int stop;
    u_int16_t idsuper; 
    u_int16_t id; 
} ThreadArgs;

pthread_t init_server_tcp_thread(int *server_tcp);
pthread_t init_listening_on_liaison_thread();
pthread_t init_listening_on_auction_thread();
pthread_t init_listening_on_validations_thread(int *sock);
pthread_t init_wait_T3_thread(ThreadArgs* args);

#endif