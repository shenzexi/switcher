#ifndef PROTOCOL_HTTP_H
#define PROTOCOL_HTTP_H

#include <stdbool.h>
#include <stddef.h>

typedef struct http_header {
    char *key;
    char *value;
    struct http_header *next;
} http_header_t;

typedef struct {
    http_header_t *headers;
    bool enabled;
} http_disguise_config_t;

http_disguise_config_t *http_disguise_create(void);
void http_disguise_add_header(http_disguise_config_t *config, const char *key, const char *value);
void http_disguise_free(http_disguise_config_t *config);
bool http_disguise_inject(http_disguise_config_t *config, char *buffer, size_t buffer_size, size_t *data_len);
bool http_disguise_is_http_request(const char *data, size_t len);

#endif
