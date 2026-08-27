#include "socks.h"
#include <stdio.h>
#include <string.h>

void print_usage(const char *prog) {
    printf("Usage: %s <proxy_host> <proxy_port> <dest_host> <dest_port> [options]\n", prog);
    printf("Options:\n");
    printf("  -u <username>     Username for authentication\n");
    printf("  -p <password>     Password for authentication\n");
    printf("  -4                Use SOCKS4 (default: SOCKS5)\n");
    printf("  -h                Show this help\n");
}

int main(int argc, char *argv[]) {
    SOCKET sock;
    char buffer[4096];
    int bytes;
    const char *proxy_host, *dest_host;
    int proxy_port, dest_port;
    const char *username = NULL;
    const char *password = NULL;
    bool use_socks4 = false;
    
    if (argc < 5) {
        print_usage(argv[0]);
        return 1;
    }
    
    proxy_host = argv[1];
    proxy_port = atoi(argv[2]);
    dest_host = argv[3];
    dest_port = atoi(argv[4]);
    
    /* Parse additional options */
    for (int i = 5; i < argc; i++) {
        if (strcmp(argv[i], "-u") == 0 && i + 1 < argc) {
            username = argv[++i];
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            password = argv[++i];
        } else if (strcmp(argv[i], "-4") == 0) {
            use_socks4 = true;
        } else if (strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }
    
    /* Initialize */
    if (socks_init() != 0) {
        printf("Failed to initialize sockets\n");
        return 1;
    }
    
    /* Connect using SOCKS5 or SOCKS4 */
    if (use_socks4) {
        printf("Connecting via SOCKS4 proxy %s:%d to %s:%d\n",
               proxy_host, proxy_port, dest_host, dest_port);
        sock = socks4_connect(proxy_host, proxy_port, dest_host, dest_port, 
                              username ? username : "anonymous");
    } else {
        printf("Connecting via SOCKS5 proxy %s:%d to %s:%d\n",
               proxy_host, proxy_port, dest_host, dest_port);
        sock = socks5_connect(proxy_host, proxy_port, dest_host, dest_port,
                              username, password);
    }
    
    if (sock < 0) {
        printf("Failed to connect\n");
        socks_cleanup();
        return 1;
    }
    
    printf("Connected successfully!\n");
    
    /* Example: Send HTTP request */
    snprintf(buffer, sizeof(buffer),
            "GET / HTTP/1.1\r\n"
            "Host: %s\r\n"
            "User-Agent: SOCKS-Client\r\n"
            "Connection: close\r\n"
            "\r\n", dest_host);
    
    if (send(sock, buffer, strlen(buffer), 0) < 0) {
        printf("Failed to send request\n");
        socks_close_socket(sock);
        socks_cleanup();
        return 1;
    }
    
    /* Receive response */
    printf("\n=== Response ===\n");
    while ((bytes = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes] = '\0';
        printf("%s", buffer);
    }
    printf("================\n");
    
    socks_close_socket(sock);
    socks_cleanup();
    return 0;
}