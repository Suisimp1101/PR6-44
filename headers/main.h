#ifndef MAIN_H
#define MAIN_H

#define T3 30

void *server_tcp_thread(void *args);
void *listening_on_liaison_thread(void *args);
void *listening_on_auction_thread(void *args);
void *listening_on_validations_thread(void *args);
void *wait_T3_thread(void *args);
int main();

#endif
