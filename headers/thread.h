#ifndef THREAD_H
#define THREAD_H

#include <pthread.h>

pthread_t init_server_tcp_thread(int *server_tcp);
pthread_t init_listening_on_liaison_thread();

#endif