#include <arpa/inet.h>
#include <pthread.h>
#include <sys/socket.h>
#include <stdatomic.h>

#include "main.h"
#include "thread.h"


/**
 * Initialise le thread server_tcp_thread
 * @returns le thread
 */
pthread_t init_server_tcp_thread(int *server_tcp)
{
    pthread_t thread;
    pthread_create(&thread, NULL, server_tcp_thread, server_tcp);
    return thread;
}

/**
 * Initialise le thread listening_on_liaison_thread
 * @returns le thread
 */
pthread_t init_listening_on_liaison_thread()
{
    pthread_t thread;
    pthread_create(&thread, NULL, listening_on_liaison_thread, NULL);
    return thread;
}

/**
 * Initialise le thread listening_on_auction_thread
 * @returns le thread
 */
pthread_t init_listening_on_auction_thread()
{
    pthread_t thread;
    pthread_create(&thread, NULL, listening_on_auction_thread, NULL);
    return thread;
}

/**
 * Initialise le thread listening_on_validations_thread
 * @returns le thread
 */
pthread_t init_listening_on_validations_thread(int *sock)
{
    pthread_t thread;
    pthread_create(&thread, NULL, listening_on_validations_thread, sock);
    return thread;
}

/**
 * Initialise le thread wait_T3_thread
 * @returns le thread
 */
pthread_t init_wait_T3_thread(ThreadArgs* args)
{
    pthread_t thread;
    pthread_create(&thread, NULL, wait_T3_thread, args); 
    return thread;
}