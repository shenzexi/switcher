#include "core.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <errno.h>

#define BUFFER_SIZE 8192

typedef struct {
    int client_fd;
    rule_t *rule;
} connection_arg_t;

static int parse_address(const char *addr, char *host, int *port) {
    const char *colon = strrchr(addr, ':');
    if (!colon) {
        return -1;
    }
    
    int host_len = colon - addr;
    if (host_len > 0) {
        strncpy(host, addr, host_len);
        host[host_len] = '\0';
    } else {
        strcpy(host, "0.0.0.0");
    }
    
    *port = atoi(colon + 1);
    return 0;
}

static int connect_target(const char *address) {
    char host[256];
    int port;
    
    if (parse_address(address, host, &port) != 0) {
        return -1;
    }
    
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        return -1;
    }
    
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host, &serv_addr.sin_addr) <= 0) {
        close(sockfd);
        return -1;
    }
    
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        close(sockfd);
        return -1;
    }
    
    return sockfd;
}

static void *io_copy_thread(void *arg) {
    int *fds = (int *)arg;
    int src = fds[0];
    int dst = fds[1];
    
    char buffer[BUFFER_SIZE];
    ssize_t n;
    
    while ((n = recv(src, buffer, sizeof(buffer), 0)) > 0) {
        if (send(dst, buffer, n, 0) <= 0) {
            break;
        }
    }
    
    shutdown(dst, SHUT_WR);
    free(fds);
    return NULL;
}

static void io_bridge(int fd1, int fd2) {
    int *fds1 = malloc(sizeof(int) * 2);
    int *fds2 = malloc(sizeof(int) * 2);
    fds1[0] = fd1;
    fds1[1] = fd2;
    fds2[0] = fd2;
    fds2[1] = fd1;
    
    pthread_t thread;
    pthread_create(&thread, NULL, io_copy_thread, fds1);
    pthread_detach(thread);
    
    io_copy_thread(fds2);
}

static void *handle_normal(void *arg) {
    connection_arg_t *conn_arg = (connection_arg_t *)arg;
    int client_fd = conn_arg->client_fd;
    rule_t *rule = conn_arg->rule;
    free(conn_arg);
    
    int target_fd = -1;
    
    for (int i = 0; i < rule->target_count; i++) {
        target_t *target = rule->targets[i];
        target_fd = connect_target(target->address);
        if (target_fd >= 0) {
            break;
        }
        log_error("[%s] Failed to connect to target: %s", rule->name, target->address);
    }
    
    if (target_fd < 0) {
        log_error("[%s] All targets failed", rule->name);
        close(client_fd);
        return NULL;
    }
    
    log_debug("[%s] Connection established to target", rule->name);
    
    io_bridge(client_fd, target_fd);
    
    close(target_fd);
    close(client_fd);
    return NULL;
}

static ssize_t wait_first_packet(int fd, char *buffer, size_t size, unsigned long timeout_ms) {
    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        return -1;
    }
    
    ssize_t n = recv(fd, buffer, size, 0);
    
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    
    return n;
}

static void *handle_regexp(void *arg) {
    connection_arg_t *conn_arg = (connection_arg_t *)arg;
    int client_fd = conn_arg->client_fd;
    rule_t *rule = conn_arg->rule;
    free(conn_arg);
    
    char first_packet[2048];
    ssize_t packet_size = wait_first_packet(client_fd, first_packet, sizeof(first_packet), 
                                           rule->first_packet_timeout);
    
    if (packet_size <= 0) {
        log_error("[%s] Failed to get first packet", rule->name);
        close(client_fd);
        return NULL;
    }
    
    int target_fd = -1;
    target_t *matched_target = NULL;
    
    for (int i = 0; i < rule->target_count; i++) {
        target_t *target = rule->targets[i];
        if (regexec(&target->regexp, first_packet, 0, NULL, 0) == 0) {
            target_fd = connect_target(target->address);
            if (target_fd >= 0) {
                matched_target = target;
                break;
            }
            log_error("[%s] Matched target %s but connection failed", rule->name, target->address);
        }
    }
    
    if (target_fd < 0) {
        log_error("[%s] No matching target found", rule->name);
        close(client_fd);
        return NULL;
    }
    
    log_debug("[%s] Connection matched and established to target: %s", 
              rule->name, matched_target->address);
    
    if (send(target_fd, first_packet, packet_size, 0) <= 0) {
        log_error("[%s] Failed to send first packet to target", rule->name);
        close(target_fd);
        close(client_fd);
        return NULL;
    }
    
    io_bridge(client_fd, target_fd);
    
    close(target_fd);
    close(client_fd);
    return NULL;
}

static void get_client_ip(struct sockaddr_in *addr, char *ip_str) {
    inet_ntop(AF_INET, &addr->sin_addr, ip_str, INET_ADDRSTRLEN);
}

void *listen_rule(void *arg) {
    rule_t *rule = (rule_t *)arg;
    
    char host[256];
    int port;
    
    if (parse_address(rule->listen, host, &port) != 0) {
        log_error("[%s] Invalid listen address: %s", rule->name, rule->listen);
        return NULL;
    }
    
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        log_error("[%s] Failed to create socket", rule->name);
        return NULL;
    }
    
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    
    if (strcmp(host, "0.0.0.0") == 0 || strlen(host) == 0) {
        serv_addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        inet_pton(AF_INET, host, &serv_addr.sin_addr);
    }
    
    if (bind(listen_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        log_error("[%s] Failed to bind to %s", rule->name, rule->listen);
        close(listen_fd);
        return NULL;
    }
    
    if (listen(listen_fd, 128) < 0) {
        log_error("[%s] Failed to listen", rule->name);
        close(listen_fd);
        return NULL;
    }
    
    log_info("[%s] Listening at %s", rule->name, rule->listen);
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            log_error("[%s] Failed to accept connection", rule->name);
            sleep(1);
            continue;
        }
        
        char client_ip[INET_ADDRSTRLEN];
        get_client_ip(&client_addr, client_ip);
        
        if (config_is_blacklisted(rule, client_ip)) {
            log_info("[%s] Disconnected IP in blacklist: %s", rule->name, client_ip);
            close(client_fd);
            continue;
        }
        
        connection_arg_t *conn_arg = malloc(sizeof(connection_arg_t));
        conn_arg->client_fd = client_fd;
        conn_arg->rule = rule;
        
        pthread_t thread;
        if (rule->enable_regexp) {
            pthread_create(&thread, NULL, handle_regexp, conn_arg);
        } else {
            pthread_create(&thread, NULL, handle_normal, conn_arg);
        }
        pthread_detach(thread);
    }
    
    close(listen_fd);
    return NULL;
}
