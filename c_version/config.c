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
        
        free(rule);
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
