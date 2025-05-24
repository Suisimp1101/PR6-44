#ifndef MAIN_H
#define MAIN_H

#define T1 5 // durée d'attente en seconde
#define T3 10
#define T4 2

void *server_tcp_thread(void *args);
void *listening_on_liaison_thread(void *args);
void *listening_on_auction_thread(void *args);
void *listening_on_validations_thread(void *args);
void *wait_T3_thread(void *args);
int main();

#endif
