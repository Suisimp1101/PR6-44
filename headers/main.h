#ifndef MAIN_H
#define MAIN_H

#define T1 5 // durée d'attente en seconde
#define T3 30
#define T4 2

int access_to_sig();
int access_to_consensus();
void modify_consensus(int x);
void *server_tcp_thread(void *args);
void *listening_on_liaison_thread(void *args);
void *listening_on_auction_thread(void *args);
void *listening_on_validations_thread(void *args);
void *wait_T3_thread(void *args);
int main();

#endif
