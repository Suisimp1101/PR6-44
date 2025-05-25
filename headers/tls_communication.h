#ifndef TLS_COMMUNICATION
#define TLS_COMMUNICATION

#include <openssl/ssl.h>

#include "message.h"

SSL *init_client_TLS(int sock, SSL_CTX **ctx);
SSL *init_server_TLS(int sockclient, SSL_CTX **ctx);
void free_TLS(int sock, SSL *ssl, SSL_CTX *ctx);
struct message recv_message_TLS(SSL *ssl, u_int8_t code);
int send_message_TLS(SSL *ssl, struct message msg);

#endif
