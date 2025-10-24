#include "protocol_http.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

http_disguise_config_t *http_disguise_create(void) {
    http_disguise_config_t *config = malloc(sizeof(http_disguise_config_t));
    config->headers = NULL;
    config->enabled = true;
    return config;
}

void http_disguise_add_header(http_disguise_config_t *config, const char *key, const char *value) {
    if (!config || !key || !value) return;
    
    http_header_t *header = malloc(sizeof(http_header_t));
    header->key = strdup(key);
    header->value = strdup(value);
    header->next = config->headers;
    config->headers = header;
}

void http_disguise_free(http_disguise_config_t *config) {
    if (!config) return;
    
    http_header_t *header = config->headers;
    while (header) {
        http_header_t *next = header->next;
        free(header->key);
        free(header->value);
        free(header);
        header = next;
    }
    free(config);
}

bool http_disguise_is_http_request(const char *data, size_t len) {
    if (len < 16) return false;
    
    const char *methods[] = {"GET ", "POST ", "PUT ", "DELETE ", "HEAD ", "OPTIONS ", "PATCH ", "CONNECT "};
    for (int i = 0; i < 8; i++) {
        if (strncmp(data, methods[i], strlen(methods[i])) == 0) {
            return true;
        }
    }
    return false;
}

bool http_disguise_inject(http_disguise_config_t *config, char *buffer, size_t buffer_size, size_t *data_len) {
    if (!config || !config->enabled || !config->headers || !buffer || !data_len) {
        return false;
    }
    
    if (!http_disguise_is_http_request(buffer, *data_len)) {
        return false;
    }
    
    char *header_end = strstr(buffer, "\r\n\r\n");
    if (!header_end) {
        header_end = strstr(buffer, "\n\n");
        if (!header_end) {
            return false;
        }
    }
    
    size_t header_section_len = header_end - buffer;
    char *last_line = header_end;
    
    while (last_line > buffer && *(last_line - 1) != '\n') {
        last_line--;
    }
    
    size_t injection_len = 0;
    char injection_buffer[2048] = {0};
    
    http_header_t *header = config->headers;
    while (header) {
        int written = snprintf(injection_buffer + injection_len, 
                              sizeof(injection_buffer) - injection_len,
                              "%s: %s\r\n", header->key, header->value);
        if (written > 0 && injection_len + written < sizeof(injection_buffer)) {
            injection_len += written;
        }
        header = header->next;
    }
    
    if (injection_len == 0) {
        return false;
    }
    
    size_t remaining_len = *data_len - header_section_len;
    if (header_section_len + injection_len + remaining_len > buffer_size) {
        log_error("Buffer too small for HTTP header injection");
        return false;
    }
    
    memmove(buffer + header_section_len + injection_len, 
            buffer + header_section_len, 
            remaining_len);
    
    memcpy(buffer + header_section_len, injection_buffer, injection_len);
    
    *data_len += injection_len;
    
    log_debug("Injected %zu bytes of HTTP headers", injection_len);
    return true;
}
