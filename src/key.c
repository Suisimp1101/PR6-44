// engendrer un clé rsa privée : openssl genrsa -out private-key.pem 2048
// engendrer la clé publique associée : openssl pkey -in private-key.pem -pubout -out public.pem
// engendrer un clé ED2519 privée : openssl genpkey -algorithm ed25519 -out private-ed.pem
// engendrer la clé publique associée : oopenssl pkey -in private-ed.pem -pubout -out public-ed.pem
// Ici le programme permet également d'engendrer un couple de clés privée et publique

// compilation : gcc signature.c -Wall -lssl -lcrypto -o sig

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <sys/types.h>
#include <arpa/inet.h>

/*
sudo apt-get install libssl-dev
*/

#include "key.h"
#include "message.h"
#include "peer_info.h"


size_t evp_pkey_to_pem(EVP_PKEY *pkey, char *buffer) {
    size_t pem_len = 0;
	BIO *bio = BIO_new(BIO_s_mem());
	if (!bio) {
		perror("evp_pkey_to_pem_string:BIO_new");
	}
	if (PEM_write_bio_PUBKEY(bio, pkey) != 1) {
		perror("evp_pkey_to_pem_string:PEM_write_bio_PUBKEY");
		BIO_free(bio);
	}
	char *pem_data = NULL;
	long len = BIO_get_mem_data(bio, &pem_data);
	if (len < 0 || len > 113) {
		perror("evp_pkey_to_pem_string:len");
		BIO_free(bio);
	}
	memcpy(buffer, pem_data, len);
	pem_len = (size_t)len;
	BIO_free(bio);
	return pem_len;
}


/**
 * Signe le message message et envoie un message de validation de code 1
 */
void sign_send_message(EVP_PKEY *pkey, char *message, size_t lmess, int sock_udp_send , int id, struct sockaddr_in6 peer){
	size_t slen;
    unsigned char *signature;
	sign(pkey, message, lmess, &signature, &slen);
	struct message code1 = get_message(1, id, lmess, slen, message, (char *)signature, NULL, 0, NULL, 0, 0, 0);
	send_message(sock_udp_send, code1, &peer);
}

/* convertit une clé privée donnée au format PEM 
 * en un objet EVP_PKEY */
EVP_PKEY *convert_private_key_to_evp_pkey(char *privkey) {
	EVP_PKEY *pkey = NULL;
	FILE *fp = fopen(privkey, "r");
	if(fp == NULL){
		perror("fopen");
		return NULL;
	}
	
	PEM_read_PrivateKey(fp, &pkey, NULL, NULL);    
	if (pkey == NULL) {
		fprintf(stderr, "erreur: PEM_read_PrivateKey\n");
		return NULL;
	}

	fclose(fp);
	return pkey; 
}

EVP_PKEY *key_to_evp(char* key, size_t len){
	BIO *bio = BIO_new_mem_buf(key, (int)len);
	EVP_PKEY *pubkey = PEM_read_bio_PUBKEY(bio, NULL, NULL, NULL);
	BIO_free(bio);
	return pubkey;
}

/* convertit une clé publique donnée au format PEM 
 * en un objet EVP_PKEY */
EVP_PKEY *convert_public_key_to_evp_pkey(char *pubkey) {
	EVP_PKEY *pkey = NULL; 
	FILE *fp = fopen(pubkey, "r");
	if(fp == NULL){
		perror("fopen");
		return NULL;
	}
	
	PEM_read_PUBKEY(fp, &pkey, NULL, NULL);   
	if (pkey == NULL) {
		fprintf(stderr, "erreur: PEM_read_PUBKEY\n");
		return NULL;
	}

	fclose(fp);
	return pkey; 
}

/* engendre puis écrit resp. dans les fichiers en paramètre, la clé ED25519
 * publique et privée
 */
int generate_ed25519_key(char* public_key_name, char* private_key_name){
	EVP_PKEY *pkey = NULL;
	EVP_PKEY_CTX *pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
	int ret = 0;
	FILE *bp_public = NULL;
	FILE* bp_private = NULL;

	// initialise le contexte pour la génération d'une paire de clés
	if(EVP_PKEY_keygen_init(pctx) <= 0){
		fprintf(stderr, "erreur EVP_PKEY_keygen_init\n");
		return ret;
	}

	// engendre une paire de clés ED25519
	EVP_PKEY_generate(pctx, &pkey);
	if(pkey == NULL) {
		fprintf(stderr, "erreur EVP_PKEY_keygen\n");
		goto err;
	}

	// sauvegarde la clé publique
	bp_public = fopen(public_key_name, "w+");
	ret = PEM_write_PUBKEY(bp_public, pkey);
	fclose(bp_public);
	if(ret != 1){
		fprintf(stderr, "erreur PEM_write_PUBKEY\n");
		goto err;
	}
	
	// sauvegarde la clé privée 
	bp_private = fopen(private_key_name, "w+");
	ret = PEM_write_PrivateKey(bp_private, pkey, NULL, NULL, 0, NULL, NULL);
	fclose(bp_private);
	if(ret != 1){
		fprintf(stderr, "PEM_write_PrivateKey error\n");
		goto err;
	}

	ret = 1;

 err:
	EVP_PKEY_free(pkey);
	EVP_PKEY_CTX_free(pctx);
	return ret;
}

/* fonctionne pour clés RSA et ED25519 */
int sign(EVP_PKEY *pkey, char *msg, u_int8_t lmess, unsigned char **sig, size_t *slen) {
	EVP_MD_CTX *mdctx = NULL;
	int ret = 0;
	
	*sig = NULL;

	/* crée le Message Digest Context */
	if(!(mdctx = EVP_MD_CTX_create())){
		fprintf(stderr, "erreur EVP_MD_CTX_create\n");
		goto err;
	}

	/* initialise l'operation DigestSign (hachage avec signature) 
	 * avec la clé privée.
	 * 3eme param (fonction de hachage) doit être NULL pour une clé ED25519
	 * puisque celle-ci utilise SHA-512 (pas de choix) 
	 * si RSA, fonction de hachage peut être EVP_sha256() */
	if(1 != EVP_DigestSignInit(mdctx, NULL, NULL, NULL, pkey)){
		fprintf(stderr, "erreur EVP_DigestSignInit\n");
		goto err;
	} 
	
	/* appel une 1ère fois de EVP_DigestSign avec le paramètre 
	 * sig à NULL afin d'obtenir la longueur de la signature */
	if(1 != EVP_DigestSign(mdctx, NULL, slen, (unsigned char *)msg, lmess)) {
		fprintf(stderr, "erreur EVP_DigestSign\n");
		goto err;
	} 

	/* alloue la mémoire pour la signature */ 
	if(!(*sig = malloc(sizeof(unsigned char) * (*slen)))) {
		fprintf(stderr, "erreur malloc\n");
		goto err;
	} 

	/* obtention de la signature */
	if(1 != EVP_DigestSign(mdctx, *sig, slen, (unsigned char *)msg, lmess)) {
		fprintf(stderr, "erreur EVP_DigestSign\n");
		goto err;
	} 

	/* Succès */
	ret = 1;
	EVP_MD_CTX_free(mdctx);
	return 1;
 
 err:
	if(ret != 1)
		fprintf(stderr, "erreur dans sign()\n");
		 
	/* nettoyage mémoire */
	if(*sig && !ret) OPENSSL_free(*sig); // = free(*sig);
	if(mdctx) EVP_MD_CTX_free(mdctx); //EVP_MD_CTX_destroy(mdctx);

	return 0;
}

/* fonctionne pour clés RSA et ED25519 */
int verify(EVP_PKEY *pubkey, char *msg, u_int8_t lmess, char *sig, u_int8_t slen) {
	EVP_MD_CTX *mdctx;
	int ret = -1;
	
	/* crée le Message Digest Context */
	if(!(mdctx = EVP_MD_CTX_create()))  return 0; //erreur

	/* initialise l'operation DigestVerify (hachage avec signature) 
	 * avec la clé publique 
	 * 3eme param (fonction de hachage) doit être NULL pour une clé ED25519
	 * puisque celle-ci utilise SHA-512 (pas de choix)
	 * si RSA, fonction de hachage peut être EVP_sha256() */
	if(1 != EVP_DigestVerifyInit(mdctx, NULL, NULL, NULL, pubkey)) {
		fprintf(stderr, "erreur EVP_DigestVerifyInit : %s\n", ERR_error_string(ERR_get_error(), NULL));
		goto err;
	}

	if(1 == EVP_DigestVerify(mdctx, (unsigned char *)sig, slen, (unsigned char *)msg, lmess))
		printf("signature ok\n"); //TODO : Enlever
	else {
		printf("document corrompu\n");
		return 0;
	}

	ret = 1;
 err:
	EVP_MD_CTX_free(mdctx);
	
	return ret;
}