#include "protocol_tls.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/bn.h>
#include <openssl/err.h>

tls_disguise_config_t *tls_disguise_create(const char *common_name) {
    tls_disguise_config_t *config = malloc(sizeof(tls_disguise_config_t));
    memset(config, 0, sizeof(tls_disguise_config_t));
    
    config->enabled = true;
    config->common_name = common_name ? strdup(common_name) : strdup("www.example.com");
    config->ssl_ctx = NULL;
    
    return config;
}

bool tls_disguise_generate_cert(tls_disguise_config_t *config) {
    if (!config) return false;
    
    EVP_PKEY *pkey = EVP_PKEY_new();
    if (!pkey) {
        log_error("Failed to create EVP_PKEY");
        return false;
    }
    
    RSA *rsa = RSA_new();
    BIGNUM *bne = BN_new();
    if (!BN_set_word(bne, RSA_F4) || !RSA_generate_key_ex(rsa, 2048, bne, NULL)) {
        log_error("Failed to generate RSA key");
        BN_free(bne);
        RSA_free(rsa);
        EVP_PKEY_free(pkey);
        return false;
    }
    BN_free(bne);
    
    if (!EVP_PKEY_assign_RSA(pkey, rsa)) {
        log_error("Failed to assign RSA key to EVP_PKEY");
        RSA_free(rsa);
        EVP_PKEY_free(pkey);
        return false;
    }
    
    X509 *x509 = X509_new();
    if (!x509) {
        log_error("Failed to create X509 certificate");
        EVP_PKEY_free(pkey);
        return false;
    }
    
    ASN1_INTEGER_set(X509_get_serialNumber(x509), 1);
    X509_gmtime_adj(X509_get_notBefore(x509), 0);
    X509_gmtime_adj(X509_get_notAfter(x509), 31536000L);
    
    X509_set_pubkey(x509, pkey);
    
    X509_NAME *name = X509_get_subject_name(x509);
    X509_NAME_add_entry_by_txt(name, "C", MBSTRING_ASC, (unsigned char *)"US", -1, -1, 0);
    X509_NAME_add_entry_by_txt(name, "O", MBSTRING_ASC, (unsigned char *)"Example Org", -1, -1, 0);
    X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, (unsigned char *)config->common_name, -1, -1, 0);
    
    X509_set_issuer_name(x509, name);
    
    if (!X509_sign(x509, pkey, EVP_sha256())) {
        log_error("Failed to sign certificate");
        X509_free(x509);
        EVP_PKEY_free(pkey);
        return false;
    }
    
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();
    
    config->ssl_ctx = SSL_CTX_new(TLS_server_method());
    if (!config->ssl_ctx) {
        log_error("Failed to create SSL_CTX");
        X509_free(x509);
        EVP_PKEY_free(pkey);
        return false;
    }
    
    if (SSL_CTX_use_certificate(config->ssl_ctx, x509) != 1) {
        log_error("Failed to use certificate");
        SSL_CTX_free(config->ssl_ctx);
        config->ssl_ctx = NULL;
        X509_free(x509);
        EVP_PKEY_free(pkey);
        return false;
    }
    
    if (SSL_CTX_use_PrivateKey(config->ssl_ctx, pkey) != 1) {
        log_error("Failed to use private key");
        SSL_CTX_free(config->ssl_ctx);
        config->ssl_ctx = NULL;
        X509_free(x509);
        EVP_PKEY_free(pkey);
        return false;
    }
    
    X509_free(x509);
    EVP_PKEY_free(pkey);
    
    log_info("Generated self-signed TLS certificate for %s", config->common_name);
    return true;
}

SSL *tls_disguise_wrap_socket(tls_disguise_config_t *config, int sockfd) {
    if (!config || !config->ssl_ctx) {
        return NULL;
    }
    
    SSL *ssl = SSL_new(config->ssl_ctx);
    if (!ssl) {
        log_error("Failed to create SSL object");
        return NULL;
    }
    
    if (SSL_set_fd(ssl, sockfd) != 1) {
        log_error("Failed to set SSL fd");
        SSL_free(ssl);
        return NULL;
    }
    
    if (SSL_accept(ssl) <= 0) {
        log_error("SSL_accept failed: %s", ERR_error_string(ERR_get_error(), NULL));
        SSL_free(ssl);
        return NULL;
    }
    
    log_debug("TLS handshake completed successfully");
    return ssl;
}

void tls_disguise_free(tls_disguise_config_t *config) {
    if (!config) return;
    
    if (config->ssl_ctx) {
        SSL_CTX_free(config->ssl_ctx);
    }
    if (config->common_name) {
        free(config->common_name);
    }
    if (config->cert_file) {
        free(config->cert_file);
    }
    if (config->key_file) {
        free(config->key_file);
    }
    free(config);
}

bool tls_disguise_is_tls_client_hello(const char *data, size_t len) {
    if (len < 6) return false;
    
    if ((unsigned char)data[0] == 0x16 && 
        (unsigned char)data[1] == 0x03 && 
        ((unsigned char)data[5] == 0x01 || (unsigned char)data[5] == 0x10)) {
        return true;
    }
    
    return false;
}
