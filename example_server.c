#include "socks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

static int server_fd = -1;

void signal_handler(int sig) {
    printf("\nShutting down server...\n");
    if (server_fd >= 0) {
        socks_close_socket(server_fd);
    }
    socks_cleanup();
    exit(0);
}

void print_usage(const char *prog) {
    printf("Usage: %s [options]\n", prog);
    printf("Options:\n");
    printf("  -p <port>         Port to listen on (default: 1080)\n");
    printf("  -c <config_file>  Configuration file with users (username:password)\n");
    printf("  -a <none|passwd>  Authentication method (default: none)\n");
    printf("  -h                Show this help\n");
    printf("\nConfig file format:\n");
    printf("  # Comments start with '#', each line contains username:password\n");
    printf("  user1:pass123\n");
    printf("  admin:securepass\n");
    printf("  test_user:test123\n");
}

int main(int argc, char *argv[]) {
    int client_fd;
    int port = 1080;
    SocksConfig config;
    SocksAuthMethod auth_method = SOCKS_AUTH_NONE;
    const char *config_file = NULL;
    
    /* Parse command line arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
            config_file = argv[++i];
        } else if (strcmp(argv[i], "-a") == 0 && i + 1 < argc) {
            if (strcmp(argv[++i], "passwd") == 0) {
                auth_method = SOCKS_AUTH_USERNAME_PASSWORD;
            } else {
                auth_method = SOCKS_AUTH_NONE;
            }
        } else if (strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            printf("Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    /* Initialize */
    if (socks_init() != 0) {
        printf("Failed to initialize sockets\n");
        return 1;
    }
    
    /* Initialize config */
    memset(&config, 0, sizeof(config));
    config.auth_method = auth_method;
    config.version = SOCKS_VERSION_5;
    
    /* Load configuration file if provided */
    if (config_file) {
        printf("Loading configuration from: %s\n", config_file);
        if (socks_load_config(config_file, &config) == 0) {
            printf("Loaded %d users from config\n", config.user_count);
            auth_method = SOCKS_AUTH_USERNAME_PASSWORD;
        } else {
            printf("Warning: Failed to load config file, continuing with no authentication\n");
            auth_method = SOCKS_AUTH_NONE;
        }
    } else {
        printf("No configuration file provided, using no authentication\n");
    }
    
    /* Print configuration */
    socks_print_config(&config);
    
    /* Setup signal handler */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    /* Create SOCKS5 server */
    printf("Starting SOCKS5 server on port %d\n", port);
    server_fd = socks5_create_server(port, auth_method);
    if (server_fd < 0) {
        printf("Failed to create server\n");
        socks_cleanup();
        return 1;
    }
    
    printf("Server is running. Press Ctrl+C to stop.\n");
    
    /* Main loop */
    while (1) {
        client_fd = socks5_accept_client(server_fd, &config);
        if (client_fd < 0) {
            printf("Failed to accept client\n");
            continue;
        }
        
        printf("New client connected\n");
        
        /* Handle connection */
        if (socks5_handle_connection(client_fd, &config) < 0) {
            printf("Failed to handle connection\n");
        } else {
            printf("Connection handled successfully\n");
        }
        
        socks_close_socket(client_fd);
    }
    
    socks_close_socket(server_fd);
    socks_cleanup();
    return 0;
}