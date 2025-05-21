#ifndef THREAD_H
#define THREAD_H

#include <pthread.h>

pthread_t init_server_tcp_thread(int *server_tcp);
pthread_t init_listening_on_liaison_thread();
pthread_t init_listening_on_consensus_thread();
pthread_t init_listening_on_validations_thread(int *sock);

#endif