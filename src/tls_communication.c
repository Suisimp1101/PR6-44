#include <openssl/ssl.h>
#include <openssl/err.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#include "message.h"

/**
 * Permet d'établir une communication TLS côté client
 * 
 * @returns l'objet SSL lié à un socket
 */
SSL *init_client_TLS(int sock, SSL_CTX **ctx)
{
    *ctx = SSL_CTX_new(TLS_client_method());
    if(!*ctx) printf("init_client_TLS:SSL_CTX_new\n");
    SSL *ssl = SSL_new(*ctx);
    if(!ssl) printf("init_client_TLS:SSL_new\n");
    SSL_set_fd(ssl, sock);
    if(SSL_connect(ssl) == -1) printf("init_client_TLS:SSL_connect\n");
    return ssl;
}

/**
 * Permet d'établir une communication TLS côté serveur
 * 
 * @returns l'objet SSL lié à un socket
 */
SSL *init_server_TLS(int sockclient, SSL_CTX **ctx)
{
    *ctx = SSL_CTX_new(TLS_server_method());
    if(!*ctx) printf("init_server_TLS:SSL_CTX_new\n");

    if (!SSL_CTX_use_certificate_file(*ctx, "serv.crt", SSL_FILETYPE_PEM) || !SSL_CTX_use_PrivateKey_file(*ctx, "serv.key", SSL_FILETYPE_PEM))
        printf("init_server_TLS:use_certificate_file||use_PrivateKey_file\n");

    SSL *ssl = SSL_new(*ctx);
    if(!ssl) printf("init_server_TLS:SSL_new\n");
    SSL_set_fd(ssl, sockclient);
    if(SSL_accept(ssl) <= 0) printf("init_server_TLS:SSL_accept\n");
    return ssl;
}

/**
 * libére les descripteurs utilisés pour la communication TLS
 */
void free_TLS(int sock, SSL *ssl, SSL_CTX *ctx)
{
    SSL_shutdown(ssl);
    close(sock);
    SSL_free(ssl);
    SSL_CTX_free(ctx);
}

/****************************************fonction message****************************************/

/**
 * @returns le struct message reçu
 */
struct message recv_message_TLS(SSL *ssl, u_int8_t code)
{
    int recv_size = sizeof_buffer(code);
    char *buffer = malloc(recv_size);
    memset(buffer, 0, recv_size);
    int ret = 0;
    if((ret = SSL_read(ssl, buffer, recv_size)) < 0)
        perror("recv_message_TLS:SSL_read");
    struct message msg = buf_to_message(buffer);
    free(buffer);
    return msg;
}

/**
 * @returns le nombre d'octets envoyés
 */
int send_message_TLS(SSL *ssl, struct message msg)
{
    int size = sizeof_buffer(msg.CODE);
    char *buffer = malloc(size);
    memset(buffer, 0, size);
    size = message_to_buf(msg, buffer);
    int ret = SSL_write(ssl, buffer, size);
    free(buffer);
    return ret;
}
