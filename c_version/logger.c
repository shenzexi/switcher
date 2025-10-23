#include "logger.h"
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <pthread.h>

static log_level_t current_level = LOG_LEVEL_INFO;
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void logger_init(log_level_t level) {
    current_level = level;
}

void logger_set_level(log_level_t level) {
    current_level = level;
}

static void log_message(const char *level_str, const char *format, va_list args) {
    pthread_mutex_lock(&log_mutex);
    
    time_t now;
    time(&now);
    struct tm *tm_info = localtime(&now);
    char time_buf[64];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", tm_info);
    
    printf("[%s] %s ", time_buf, level_str);
    vprintf(format, args);
    printf("\n");
    fflush(stdout);
    
    pthread_mutex_unlock(&log_mutex);
}

void log_debug(const char *format, ...) {
    if (current_level > LOG_LEVEL_DEBUG) return;
    
    va_list args;
    va_start(args, format);
    log_message("DEBUG", format, args);
    va_end(args);
}

void log_info(const char *format, ...) {
    if (current_level > LOG_LEVEL_INFO) return;
    
    va_list args;
    va_start(args, format);
    log_message("INFO", format, args);
    va_end(args);
}

void log_error(const char *format, ...) {
    if (current_level > LOG_LEVEL_ERROR) return;
    
    va_list args;
    va_start(args, format);
    log_message("ERROR", format, args);
    va_end(args);
}
