#ifndef TRAFFIC_LOG_H
#define TRAFFIC_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

typedef struct {
    char *log_file;
    bool enabled;
    bool log_content;
    size_t max_content_bytes;
} traffic_log_config_t;

typedef struct {
    char *client_ip;
    char *target_address;
    time_t start_time;
    time_t end_time;
    size_t bytes_sent;
    size_t bytes_received;
} traffic_session_t;

traffic_log_config_t *traffic_log_create(const char *log_file);
void traffic_log_free(traffic_log_config_t *config);
traffic_session_t *traffic_session_create(const char *client_ip, const char *target_address);
void traffic_session_free(traffic_session_t *session);
void traffic_log_session_start(traffic_log_config_t *config, traffic_session_t *session);
void traffic_log_session_end(traffic_log_config_t *config, traffic_session_t *session);
void traffic_log_data(traffic_log_config_t *config, traffic_session_t *session, 
                     const char *direction, const void *data, size_t len);

#endif
