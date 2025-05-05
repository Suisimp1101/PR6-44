#ifndef MAIN_H
#define MAIN_H

void *server_tcp_thread(void *args);
void *listening_on_liaison_thread(void *args);
int main();

#endif
