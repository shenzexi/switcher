#ifndef PROTOCOL_TLS_H
#define PROTOCOL_TLS_H

#include <stdbool.h>
#include <openssl/ssl.h>

typedef struct {
    bool enabled;
    char *cert_file;
    char *key_file;
    char *common_name;
    SSL_CTX *ssl_ctx;
} tls_disguise_config_t;

tls_disguise_config_t *tls_disguise_create(const char *common_name);
bool tls_disguise_generate_cert(tls_disguise_config_t *config);
SSL *tls_disguise_wrap_socket(tls_disguise_config_t *config, int sockfd);
void tls_disguise_free(tls_disguise_config_t *config);
bool tls_disguise_is_tls_client_hello(const char *data, size_t len);

#endif
