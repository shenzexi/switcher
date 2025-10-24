#include "routing.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>

routing_config_t *routing_config_create(void) {
    routing_config_t *config = malloc(sizeof(routing_config_t));
    config->conditions = NULL;
    config->enabled = true;
    return config;
}

void routing_config_free(routing_config_t *config) {
    if (!config) return;
    
    routing_condition_t *condition = config->conditions;
    while (condition) {
        routing_condition_t *next = condition->next;
        
        if (condition->time_ranges) {
            free(condition->time_ranges);
        }
        if (condition->ip_ranges) {
            free(condition->ip_ranges);
        }
        if (condition->target_address) {
            free(condition->target_address);
        }
        free(condition);
        condition = next;
    }
    free(config);
}

routing_condition_t *routing_condition_create(const char *target_address) {
    routing_condition_t *condition = malloc(sizeof(routing_condition_t));
    memset(condition, 0, sizeof(routing_condition_t));
    condition->target_address = strdup(target_address);
    condition->next = NULL;
    return condition;
}

void routing_condition_add_time_range(routing_condition_t *condition, int sh, int sm, int eh, int em) {
    if (!condition) return;
    
    condition->time_range_count++;
    condition->time_ranges = realloc(condition->time_ranges, 
                                    sizeof(time_range_t) * condition->time_range_count);
    
    time_range_t *range = &condition->time_ranges[condition->time_range_count - 1];
    range->start_hour = sh;
    range->start_minute = sm;
    range->end_hour = eh;
    range->end_minute = em;
}

void routing_condition_add_ip_range(routing_condition_t *condition, const char *ip_start, const char *ip_end) {
    if (!condition || !ip_start || !ip_end) return;
    
    condition->ip_range_count++;
    condition->ip_ranges = realloc(condition->ip_ranges, 
                                  sizeof(ip_range_t) * condition->ip_range_count);
    
    ip_range_t *range = &condition->ip_ranges[condition->ip_range_count - 1];
    inet_pton(AF_INET, ip_start, range->ip_start);
    inet_pton(AF_INET, ip_end, range->ip_end);
}

void routing_config_add_condition(routing_config_t *config, routing_condition_t *condition) {
    if (!config || !condition) return;
    
    condition->next = config->conditions;
    config->conditions = condition;
}

bool routing_check_time_in_range(time_range_t *range, struct tm *tm) {
    if (!range || !tm) return false;
    
    int current_minutes = tm->tm_hour * 60 + tm->tm_min;
    int start_minutes = range->start_hour * 60 + range->start_minute;
    int end_minutes = range->end_hour * 60 + range->end_minute;
    
    if (start_minutes <= end_minutes) {
        return current_minutes >= start_minutes && current_minutes <= end_minutes;
    } else {
        return current_minutes >= start_minutes || current_minutes <= end_minutes;
    }
}

bool routing_check_ip_in_range(ip_range_t *range, const unsigned char *ip) {
    if (!range || !ip) return false;
    
    unsigned int ip_num = (ip[0] << 24) | (ip[1] << 16) | (ip[2] << 8) | ip[3];
    unsigned int start_num = (range->ip_start[0] << 24) | (range->ip_start[1] << 16) | 
                            (range->ip_start[2] << 8) | range->ip_start[3];
    unsigned int end_num = (range->ip_end[0] << 24) | (range->ip_end[1] << 16) | 
                          (range->ip_end[2] << 8) | range->ip_end[3];
    
    return ip_num >= start_num && ip_num <= end_num;
}

const char *routing_config_match(routing_config_t *config, const char *client_ip, time_t current_time) {
    if (!config || !config->enabled) return NULL;
    
    unsigned char ip_bytes[4];
    if (inet_pton(AF_INET, client_ip, ip_bytes) != 1) {
        return NULL;
    }
    
    struct tm *tm = localtime(&current_time);
    if (!tm) return NULL;
    
    routing_condition_t *condition = config->conditions;
    while (condition) {
        bool time_match = (condition->time_range_count == 0);
        bool ip_match = (condition->ip_range_count == 0);
        
        for (int i = 0; i < condition->time_range_count; i++) {
            if (routing_check_time_in_range(&condition->time_ranges[i], tm)) {
                time_match = true;
                break;
            }
        }
        
        for (int i = 0; i < condition->ip_range_count; i++) {
            if (routing_check_ip_in_range(&condition->ip_ranges[i], ip_bytes)) {
                ip_match = true;
                break;
            }
        }
        
        if (time_match && ip_match) {
            log_debug("Routing matched condition for target: %s", condition->target_address);
            return condition->target_address;
        }
        
        condition = condition->next;
    }
    
    return NULL;
}
