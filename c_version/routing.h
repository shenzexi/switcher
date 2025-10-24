#ifndef ROUTING_H
#define ROUTING_H

#include <stdbool.h>
#include <time.h>

typedef struct {
    int start_hour;
    int start_minute;
    int end_hour;
    int end_minute;
} time_range_t;

typedef struct {
    unsigned char ip_start[4];
    unsigned char ip_end[4];
} ip_range_t;

typedef struct routing_condition {
    time_range_t *time_ranges;
    int time_range_count;
    ip_range_t *ip_ranges;
    int ip_range_count;
    char *target_address;
    struct routing_condition *next;
} routing_condition_t;

typedef struct {
    routing_condition_t *conditions;
    bool enabled;
} routing_config_t;

routing_config_t *routing_config_create(void);
void routing_config_free(routing_config_t *config);
routing_condition_t *routing_condition_create(const char *target_address);
void routing_condition_add_time_range(routing_condition_t *condition, int sh, int sm, int eh, int em);
void routing_condition_add_ip_range(routing_condition_t *condition, const char *ip_start, const char *ip_end);
void routing_config_add_condition(routing_config_t *config, routing_condition_t *condition);
const char *routing_config_match(routing_config_t *config, const char *client_ip, time_t current_time);
bool routing_check_time_in_range(time_range_t *range, struct tm *tm);
bool routing_check_ip_in_range(ip_range_t *range, const unsigned char *ip);

#endif
