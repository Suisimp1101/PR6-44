#ifndef LIAISON_H
#define LIAISON_H

#define ADRESSE_LIAISON "ff12::1:2:3"
#define PORT_LIAISON 8080

#define T2 5 // durée d'attente en seconde

struct sockaddr_in6 linking_group_init();
int join_auction();


#endif
