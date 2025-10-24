#include "traffic_log.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

traffic_log_config_t *traffic_log_create(const char *log_file) {
    traffic_log_config_t *config = malloc(sizeof(traffic_log_config_t));
    config->log_file = log_file ? strdup(log_file) : strdup("traffic.log");
    config->enabled = true;
    config->log_content = false;
    config->max_content_bytes = 1024;
    return config;
}

void traffic_log_free(traffic_log_config_t *config) {
    if (!config) return;
    
    if (config->log_file) {
        free(config->log_file);
    }
    free(config);
}

traffic_session_t *traffic_session_create(const char *client_ip, const char *target_address) {
    traffic_session_t *session = malloc(sizeof(traffic_session_t));
    memset(session, 0, sizeof(traffic_session_t));
    
    session->client_ip = strdup(client_ip);
    session->target_address = strdup(target_address);
    session->start_time = time(NULL);
    session->bytes_sent = 0;
    session->bytes_received = 0;
    
    return session;
}

void traffic_session_free(traffic_session_t *session) {
    if (!session) return;
    
    if (session->client_ip) {
        free(session->client_ip);
    }
    if (session->target_address) {
        free(session->target_address);
    }
    free(session);
}

void traffic_log_session_start(traffic_log_config_t *config, traffic_session_t *session) {
    if (!config || !config->enabled || !session) return;
    
    pthread_mutex_lock(&log_mutex);
    
    FILE *f = fopen(config->log_file, "a");
    if (f) {
        char time_str[64];
        struct tm *tm = localtime(&session->start_time);
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm);
        
        fprintf(f, "[%s] SESSION_START client=%s target=%s\n",
                time_str, session->client_ip, session->target_address);
        fclose(f);
    }
    
    pthread_mutex_unlock(&log_mutex);
}

void traffic_log_session_end(traffic_log_config_t *config, traffic_session_t *session) {
    if (!config || !config->enabled || !session) return;
    
    session->end_time = time(NULL);
    
    pthread_mutex_lock(&log_mutex);
    
    FILE *f = fopen(config->log_file, "a");
    if (f) {
        char time_str[64];
        struct tm *tm = localtime(&session->end_time);
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm);
        
        double duration = difftime(session->end_time, session->start_time);
        
        fprintf(f, "[%s] SESSION_END client=%s target=%s duration=%.0fs sent=%zu received=%zu\n",
                time_str, session->client_ip, session->target_address,
                duration, session->bytes_sent, session->bytes_received);
        fclose(f);
    }
    
    pthread_mutex_unlock(&log_mutex);
}

void traffic_log_data(traffic_log_config_t *config, traffic_session_t *session,
                     const char *direction, const void *data, size_t len) {
    if (!config || !config->enabled || !session || !direction) return;
    
    if (strcmp(direction, "sent") == 0) {
        session->bytes_sent += len;
    } else if (strcmp(direction, "received") == 0) {
        session->bytes_received += len;
    }
    
    if (!config->log_content) return;
    
    pthread_mutex_lock(&log_mutex);
    
    FILE *f = fopen(config->log_file, "a");
    if (f) {
        time_t now = time(NULL);
        char time_str[64];
        struct tm *tm = localtime(&now);
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm);
        
        size_t log_len = len < config->max_content_bytes ? len : config->max_content_bytes;
        
        fprintf(f, "[%s] DATA client=%s direction=%s bytes=%zu\n",
                time_str, session->client_ip, direction, len);
        
        if (data && log_len > 0) {
            fprintf(f, "  Content: ");
            const unsigned char *bytes = data;
            for (size_t i = 0; i < log_len; i++) {
                if (bytes[i] >= 32 && bytes[i] < 127) {
                    fputc(bytes[i], f);
                } else {
                    fprintf(f, "\\x%02x", bytes[i]);
                }
            }
            if (len > log_len) {
                fprintf(f, "... (%zu more bytes)", len - log_len);
            }
            fprintf(f, "\n");
        }
        
        fclose(f);
    }
    
    pthread_mutex_unlock(&log_mutex);
}
