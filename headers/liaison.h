#ifndef LIAISON_H
#define LIAISON_H

#define ADRESSE_LIAISON "ff12::1:2:3"   // adresse utilisée pour le groupe multicast liaison
#define PORT_LIAISON 8080               // port utilisé pour le multicast liaison

#define T2 5 // durée d'attente en seconde

int join_auction(int sock_udp, int sock_tcp);

#endif
