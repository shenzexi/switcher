#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cjson/cJSON.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char *content = malloc(size + 1);
    if (!content) {
        fclose(f);
        return NULL;
    }
    
    size_t read_size = fread(content, 1, size, f);
    content[read_size] = '\0';
    fclose(f);
    
    return content;
}

static log_level_t parse_log_level(const char *level_str) {
    if (strcmp(level_str, "debug") == 0) {
        return LOG_LEVEL_DEBUG;
    } else if (strcmp(level_str, "info") == 0) {
        return LOG_LEVEL_INFO;
    } else if (strcmp(level_str, "error") == 0) {
        return LOG_LEVEL_ERROR;
    }
    return LOG_LEVEL_INFO;
}

static blacklist_node_t *parse_blacklist(cJSON *blacklist_json) {
    if (!blacklist_json || !cJSON_IsObject(blacklist_json)) {
        return NULL;
    }
    
    blacklist_node_t *head = NULL;
    blacklist_node_t *tail = NULL;
    
    cJSON *item = NULL;
    cJSON_ArrayForEach(item, blacklist_json) {
        if (cJSON_IsTrue(item)) {
            blacklist_node_t *node = malloc(sizeof(blacklist_node_t));
            node->ip = strdup(item->string);
            node->next = NULL;
            
            if (tail) {
                tail->next = node;
                tail = node;
            } else {
                head = tail = node;
            }
        }
    }
    
    return head;
}

static target_t *parse_target(cJSON *target_json, bool enable_regexp) {
    target_t *target = malloc(sizeof(target_t));
    memset(target, 0, sizeof(target_t));
    
    cJSON *address = cJSON_GetObjectItem(target_json, "address");
    if (!address || !cJSON_IsString(address)) {
        free(target);
        return NULL;
    }
    target->address = strdup(address->valuestring);
    
    if (enable_regexp) {
        cJSON *regexp = cJSON_GetObjectItem(target_json, "regexp");
        if (regexp && cJSON_IsString(regexp)) {
            target->regexp_str = strdup(regexp->valuestring);
            if (regcomp(&target->regexp, regexp->valuestring, REG_EXTENDED | REG_NOSUB) != 0) {
                log_error("Failed to compile regex: %s", regexp->valuestring);
                free(target->address);
                free(target->regexp_str);
                free(target);
                return NULL;
            }
        }
    }
    
    return target;
}

static rule_t *parse_rule(cJSON *rule_json) {
    rule_t *rule = malloc(sizeof(rule_t));
    memset(rule, 0, sizeof(rule_t));
    
    cJSON *name = cJSON_GetObjectItem(rule_json, "name");
    if (!name || !cJSON_IsString(name)) {
        log_error("Rule missing name");
        free(rule);
        return NULL;
    }
    rule->name = strdup(name->valuestring);
    
    cJSON *listen = cJSON_GetObjectItem(rule_json, "listen");
    if (!listen || !cJSON_IsString(listen)) {
        log_error("Rule missing listen address");
        free(rule->name);
        free(rule);
        return NULL;
    }
    rule->listen = strdup(listen->valuestring);
    
    cJSON *enable_regexp = cJSON_GetObjectItem(rule_json, "enable_regexp");
    rule->enable_regexp = enable_regexp && cJSON_IsTrue(enable_regexp);
    
    cJSON *timeout = cJSON_GetObjectItem(rule_json, "first_packet_timeout");
    if (timeout && cJSON_IsNumber(timeout)) {
        rule->first_packet_timeout = (unsigned long)timeout->valuedouble;
    } else if (rule->enable_regexp) {
        rule->first_packet_timeout = 5000;
    }
    
    cJSON *blacklist = cJSON_GetObjectItem(rule_json, "blacklist");
    rule->blacklist = parse_blacklist(blacklist);
    
    cJSON *http_disguise = cJSON_GetObjectItem(rule_json, "http_disguise");
    if (http_disguise && cJSON_IsObject(http_disguise)) {
        cJSON *enabled = cJSON_GetObjectItem(http_disguise, "enabled");
        if (enabled && cJSON_IsTrue(enabled)) {
            rule->http_disguise = http_disguise_create();
            cJSON *headers = cJSON_GetObjectItem(http_disguise, "headers");
            if (headers && cJSON_IsObject(headers)) {
                cJSON *header = NULL;
                cJSON_ArrayForEach(header, headers) {
                    if (cJSON_IsString(header)) {
                        http_disguise_add_header(rule->http_disguise, header->string, header->valuestring);
                    }
                }
            }
        }
    }
    
    cJSON *tls_disguise = cJSON_GetObjectItem(rule_json, "tls_disguise");
    if (tls_disguise && cJSON_IsObject(tls_disguise)) {
        cJSON *enabled = cJSON_GetObjectItem(tls_disguise, "enabled");
        if (enabled && cJSON_IsTrue(enabled)) {
            cJSON *cn = cJSON_GetObjectItem(tls_disguise, "common_name");
            const char *common_name = (cn && cJSON_IsString(cn)) ? cn->valuestring : "www.example.com";
            rule->tls_disguise = tls_disguise_create(common_name);
            tls_disguise_generate_cert(rule->tls_disguise);
        }
    }
    
    cJSON *routing = cJSON_GetObjectItem(rule_json, "routing");
    if (routing && cJSON_IsObject(routing)) {
        cJSON *enabled = cJSON_GetObjectItem(routing, "enabled");
        if (enabled && cJSON_IsTrue(enabled)) {
            rule->routing = routing_config_create();
            cJSON *conditions = cJSON_GetObjectItem(routing, "conditions");
            if (conditions && cJSON_IsArray(conditions)) {
                cJSON *cond_json;
                cJSON_ArrayForEach(cond_json, conditions) {
                    cJSON *target = cJSON_GetObjectItem(cond_json, "target");
                    if (target && cJSON_IsString(target)) {
                        routing_condition_t *cond = routing_condition_create(target->valuestring);
                        
                        cJSON *time_ranges = cJSON_GetObjectItem(cond_json, "time_ranges");
                        if (time_ranges && cJSON_IsArray(time_ranges)) {
                            cJSON *tr;
                            cJSON_ArrayForEach(tr, time_ranges) {
                                cJSON *start = cJSON_GetObjectItem(tr, "start");
                                cJSON *end = cJSON_GetObjectItem(tr, "end");
                                if (start && end && cJSON_IsString(start) && cJSON_IsString(end)) {
                                    int sh, sm, eh, em;
                                    if (sscanf(start->valuestring, "%d:%d", &sh, &sm) == 2 &&
                                        sscanf(end->valuestring, "%d:%d", &eh, &em) == 2) {
                                        routing_condition_add_time_range(cond, sh, sm, eh, em);
                                    }
                                }
                            }
                        }
                        
                        cJSON *ip_ranges = cJSON_GetObjectItem(cond_json, "ip_ranges");
                        if (ip_ranges && cJSON_IsArray(ip_ranges)) {
                            cJSON *ir;
                            cJSON_ArrayForEach(ir, ip_ranges) {
                                cJSON *start = cJSON_GetObjectItem(ir, "start");
                                cJSON *end = cJSON_GetObjectItem(ir, "end");
                                if (start && end && cJSON_IsString(start) && cJSON_IsString(end)) {
                                    routing_condition_add_ip_range(cond, start->valuestring, end->valuestring);
                                }
                            }
                        }
                        
                        routing_config_add_condition(rule->routing, cond);
                    }
                }
            }
        }
    }
    
    cJSON *traffic_log = cJSON_GetObjectItem(rule_json, "traffic_log");
    if (traffic_log && cJSON_IsObject(traffic_log)) {
        cJSON *enabled = cJSON_GetObjectItem(traffic_log, "enabled");
        if (enabled && cJSON_IsTrue(enabled)) {
            cJSON *log_file = cJSON_GetObjectItem(traffic_log, "log_file");
            const char *file = (log_file && cJSON_IsString(log_file)) ? log_file->valuestring : "traffic.log";
            rule->traffic_log = traffic_log_create(file);
            
            cJSON *log_content = cJSON_GetObjectItem(traffic_log, "log_content");
            if (log_content && cJSON_IsTrue(log_content)) {
                rule->traffic_log->log_content = true;
            }
            
            cJSON *max_bytes = cJSON_GetObjectItem(traffic_log, "max_content_bytes");
            if (max_bytes && cJSON_IsNumber(max_bytes)) {
                rule->traffic_log->max_content_bytes = (size_t)max_bytes->valuedouble;
            }
        }
    }
    
    cJSON *targets = cJSON_GetObjectItem(rule_json, "targets");
    if (!targets || !cJSON_IsArray(targets)) {
        log_error("Rule missing targets");
        free(rule->name);
        free(rule->listen);
        free(rule);
        return NULL;
    }
    
    rule->target_count = cJSON_GetArraySize(targets);
    if (rule->target_count == 0) {
        log_error("Rule has no targets");
        free(rule->name);
        free(rule->listen);
        free(rule);
        return NULL;
    }
    
    rule->targets = malloc(sizeof(target_t*) * rule->target_count);
    
    int i;
    cJSON *target_json;
    i = 0;
    cJSON_ArrayForEach(target_json, targets) {
        target_t *target = parse_target(target_json, rule->enable_regexp);
        if (!target) {
            for (int j = 0; j < i; j++) {
                free(rule->targets[j]->address);
                if (rule->targets[j]->regexp_str) {
                    free(rule->targets[j]->regexp_str);
                    regfree(&rule->targets[j]->regexp);
                }
                free(rule->targets[j]);
            }
            free(rule->targets);
            free(rule->name);
            free(rule->listen);
            free(rule);
            return NULL;
        }
        rule->targets[i++] = target;
    }
    
    return rule;
}

config_t *config_load(const char *path) {
    char *content = read_file(path);
    if (!content) {
        log_error("Failed to read config file: %s", path);
        return NULL;
    }
    
    cJSON *root = cJSON_Parse(content);
    free(content);
    
    if (!root) {
        log_error("Failed to parse config JSON");
        return NULL;
    }
    
    config_t *config = malloc(sizeof(config_t));
    memset(config, 0, sizeof(config_t));
    
    cJSON *log_level = cJSON_GetObjectItem(root, "log_level");
    if (log_level && cJSON_IsString(log_level)) {
        config->log_level = parse_log_level(log_level->valuestring);
    } else {
        config->log_level = LOG_LEVEL_INFO;
    }
    
    cJSON *crypto_key = cJSON_GetObjectItem(root, "crypto_key");
    if (crypto_key && cJSON_IsString(crypto_key)) {
        config->crypto_key = strdup(crypto_key->valuestring);
    }
    
    cJSON *rules = cJSON_GetObjectItem(root, "rules");
    if (!rules || !cJSON_IsArray(rules)) {
        log_error("Config missing rules");
        cJSON_Delete(root);
        free(config);
        return NULL;
    }
    
    config->rule_count = cJSON_GetArraySize(rules);
    if (config->rule_count == 0) {
        log_error("Config has no rules");
        cJSON_Delete(root);
        free(config);
        return NULL;
    }
    
    config->rules = malloc(sizeof(rule_t*) * config->rule_count);
    
    int i = 0;
    cJSON *rule_json;
    cJSON_ArrayForEach(rule_json, rules) {
        rule_t *rule = parse_rule(rule_json);
        if (!rule) {
            log_error("Failed to parse rule at index %d", i);
            for (int j = 0; j < i; j++) {
                free(rule->name);
                free(rule->listen);
                for (int k = 0; k < config->rules[j]->target_count; k++) {
                    free(config->rules[j]->targets[k]->address);
                    if (config->rules[j]->targets[k]->regexp_str) {
                        free(config->rules[j]->targets[k]->regexp_str);
                        regfree(&config->rules[j]->targets[k]->regexp);
                    }
                    free(config->rules[j]->targets[k]);
                }
                free(config->rules[j]->targets);
                free(config->rules[j]);
            }
            free(config->rules);
            free(config);
            cJSON_Delete(root);
            return NULL;
        }
        config->rules[i++] = rule;
    }
    
    cJSON_Delete(root);
    return config;
}

void config_free(config_t *config) {
    if (!config) return;
    
    for (int i = 0; i < config->rule_count; i++) {
        rule_t *rule = config->rules[i];
        free(rule->name);
        free(rule->listen);
        
        for (int j = 0; j < rule->target_count; j++) {
            free(rule->targets[j]->address);
            if (rule->targets[j]->regexp_str) {
                free(rule->targets[j]->regexp_str);
                regfree(&rule->targets[j]->regexp);
            }
            free(rule->targets[j]);
        }
        free(rule->targets);
        
        blacklist_node_t *node = rule->blacklist;
        while (node) {
            blacklist_node_t *next = node->next;
            free(node->ip);
            free(node);
            node = next;
        }
        
        if (rule->http_disguise) {
            http_disguise_free(rule->http_disguise);
        }
        if (rule->tls_disguise) {
            tls_disguise_free(rule->tls_disguise);
        }
        if (rule->routing) {
            routing_config_free(rule->routing);
        }
        if (rule->traffic_log) {
            traffic_log_free(rule->traffic_log);
        }
        
        free(rule);
    }
    
    if (config->crypto_key) {
        free(config->crypto_key);
    }
    
    free(config->rules);
    free(config);
}

bool config_is_blacklisted(rule_t *rule, const char *ip) {
    if (!rule->blacklist) return false;
    
    blacklist_node_t *node = rule->blacklist;
    while (node) {
        if (strcmp(node->ip, ip) == 0) {
            return true;
        }
        node = node->next;
    }
    
    return false;
}
