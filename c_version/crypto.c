#include "crypto.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

static unsigned char encryption_key[32];
static int crypto_initialized = 0;

void crypto_init(const char *master_key) {
    if (crypto_initialized) {
        return;
    }
    
    if (!master_key || strlen(master_key) == 0) {
        master_key = "default_switcher_key_v2";
    }
    
    SHA256((unsigned char *)master_key, strlen(master_key), encryption_key);
    crypto_initialized = 1;
    log_debug("Crypto module initialized");
}

void crypto_cleanup(void) {
    if (crypto_initialized) {
        crypto_secure_zero(encryption_key, sizeof(encryption_key));
        crypto_initialized = 0;
    }
}

char *crypto_encrypt_string(const char *plaintext) {
    if (!crypto_initialized || !plaintext) {
        return NULL;
    }
    
    size_t plaintext_len = strlen(plaintext);
    unsigned char iv[16];
    if (!RAND_bytes(iv, sizeof(iv))) {
        log_error("Failed to generate random IV");
        return NULL;
    }
    
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        return NULL;
    }
    
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, encryption_key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return NULL;
    }
    
    unsigned char *ciphertext = malloc(plaintext_len + EVP_CIPHER_block_size(EVP_aes_256_cbc()));
    int len, ciphertext_len;
    
    if (EVP_EncryptUpdate(ctx, ciphertext, &len, (unsigned char *)plaintext, plaintext_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(ciphertext);
        return NULL;
    }
    ciphertext_len = len;
    
    if (EVP_EncryptFinal_ex(ctx, ciphertext + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(ciphertext);
        return NULL;
    }
    ciphertext_len += len;
    
    EVP_CIPHER_CTX_free(ctx);
    
    size_t result_len = 16 + ciphertext_len;
    char *result = malloc(result_len * 2 + 1);
    
    for (int i = 0; i < 16; i++) {
        sprintf(result + i * 2, "%02x", iv[i]);
    }
    for (int i = 0; i < ciphertext_len; i++) {
        sprintf(result + 32 + i * 2, "%02x", ciphertext[i]);
    }
    
    free(ciphertext);
    return result;
}

char *crypto_decrypt_string(const char *ciphertext_hex) {
    if (!crypto_initialized || !ciphertext_hex) {
        return NULL;
    }
    
    size_t hex_len = strlen(ciphertext_hex);
    if (hex_len < 32 || hex_len % 2 != 0) {
        return NULL;
    }
    
    unsigned char iv[16];
    for (int i = 0; i < 16; i++) {
        sscanf(ciphertext_hex + i * 2, "%2hhx", &iv[i]);
    }
    
    size_t ciphertext_len = (hex_len - 32) / 2;
    unsigned char *ciphertext = malloc(ciphertext_len);
    for (size_t i = 0; i < ciphertext_len; i++) {
        sscanf(ciphertext_hex + 32 + i * 2, "%2hhx", &ciphertext[i]);
    }
    
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        free(ciphertext);
        return NULL;
    }
    
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, encryption_key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(ciphertext);
        return NULL;
    }
    
    unsigned char *plaintext = malloc(ciphertext_len + EVP_CIPHER_block_size(EVP_aes_256_cbc()));
    int len, plaintext_len;
    
    if (EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(ciphertext);
        free(plaintext);
        return NULL;
    }
    plaintext_len = len;
    
    if (EVP_DecryptFinal_ex(ctx, plaintext + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(ciphertext);
        free(plaintext);
        return NULL;
    }
    plaintext_len += len;
    
    EVP_CIPHER_CTX_free(ctx);
    free(ciphertext);
    
    plaintext[plaintext_len] = '\0';
    return (char *)plaintext;
}

void crypto_secure_zero(void *ptr, size_t len) {
    if (ptr) {
        volatile unsigned char *p = ptr;
        while (len--) {
            *p++ = 0;
        }
    }
}
