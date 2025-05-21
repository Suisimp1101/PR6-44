#ifndef MAIN_H
#define MAIN_H

#define T1 5 // durée d'attente en seconde

void *server_tcp_thread(void *args);
void *listening_on_liaison_thread(void *args);
void *listening_on_consensus_thread(void *args);
void *listening_on_validations_thread(void *args);
int main();

#endif
