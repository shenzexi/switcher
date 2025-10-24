#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <signal.h>
#include "logger.h"
#include "config.h"
#include "core.h"
#include "crypto.h"

#define VERSION "2.0"

static config_t *global_config = NULL;

static void signal_handler(int signum) {
    log_info("Received signal %d, exiting...", signum);
    if (global_config) {
        config_free(global_config);
    }
    crypto_cleanup();
    exit(0);
}

int main(int argc, char *argv[]) {
    const char *config_path = "config.json";
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--config") == 0 || strcmp(argv[i], "-c") == 0) {
            if (i + 1 < argc) {
                config_path = argv[i + 1];
                i++;
            }
        }
    }
    
    logger_init(LOG_LEVEL_INFO);
    
    global_config = config_load(config_path);
    if (!global_config) {
        log_error("Failed to load config");
        return 1;
    }
    
    logger_set_level(global_config->log_level);
    
    crypto_init(global_config->crypto_key);
    
    log_info("Switcher %s with advanced features", VERSION);
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    pthread_t *threads = malloc(sizeof(pthread_t) * global_config->rule_count);
    
    for (int i = 0; i < global_config->rule_count; i++) {
        pthread_create(&threads[i], NULL, listen_rule, global_config->rules[i]);
    }
    
    for (int i = 0; i < global_config->rule_count; i++) {
        pthread_join(threads[i], NULL);
    }
    
    free(threads);
    config_free(global_config);
    crypto_cleanup();
    
    log_info("Program exited");
    
    return 0;
}
