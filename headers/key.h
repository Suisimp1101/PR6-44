#ifndef KEY_H
#define KEY_H

#include <openssl/evp.h>

EVP_PKEY *convert_private_key_to_evp_pkey(char *privkey);
EVP_PKEY *convert_public_key_to_evp_pkey(char *pubkey);
EVP_PKEY *key_to_evp(char* key);
int generate_ed25519_key(char* public_key_name, char* private_key_name);
int sign(EVP_PKEY *pkey, char *msg, u_int8_t lmess, unsigned char **sig, size_t *slen);
int verify(EVP_PKEY *pubkey, char *msg, u_int8_t lmess, char *sig, u_int8_t slen);

#endif