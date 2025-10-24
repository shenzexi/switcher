#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <regex.h>
#include "logger.h"
#include "protocol_http.h"
#include "protocol_tls.h"
#include "routing.h"
#include "traffic_log.h"

typedef struct {
    char *regexp_str;
    regex_t regexp;
    char *address;
} target_t;

typedef struct blacklist_node {
    char *ip;
    struct blacklist_node *next;
} blacklist_node_t;

typedef struct {
    char *name;
    char *listen;
    bool enable_regexp;
    target_t **targets;
    int target_count;
    unsigned long first_packet_timeout;
    blacklist_node_t *blacklist;
    http_disguise_config_t *http_disguise;
    tls_disguise_config_t *tls_disguise;
    routing_config_t *routing;
    traffic_log_config_t *traffic_log;
} rule_t;

typedef struct {
    log_level_t log_level;
    rule_t **rules;
    int rule_count;
    char *crypto_key;
} config_t;

config_t *config_load(const char *path);
void config_free(config_t *config);
bool config_is_blacklisted(rule_t *rule, const char *ip);

#endif
