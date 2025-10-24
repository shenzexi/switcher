#ifndef CRYPTO_H
#define CRYPTO_H

#include <stddef.h>

void crypto_init(const char *master_key);
void crypto_cleanup(void);
char *crypto_encrypt_string(const char *plaintext);
char *crypto_decrypt_string(const char *ciphertext);
void crypto_secure_zero(void *ptr, size_t len);

#endif
