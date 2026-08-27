#include "socks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
    #pragma comment(lib, "ws2_32.lib")
#endif

static SocksConfig g_config = {
    .version = SOCKS_VERSION_5,
    .auth_method = SOCKS_AUTH_NONE,
    .username = {0},
    .password = {0},
    .user_count = 0,
    .auth_required = false
};


int socks_init(void) {
#ifdef _WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        return -1;
    }
#endif
    return 0;
}


void socks_cleanup(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}


void socks_set_auth_credentials(const char *username, const char *password) {
    if (username) {
        strncpy(g_config.username, username, sizeof(g_config.username) - 1);
        g_config.username[sizeof(g_config.username) - 1] = '\0';
    }
    if (password) {
        strncpy(g_config.password, password, sizeof(g_config.password) - 1);
        g_config.password[sizeof(g_config.password) - 1] = '\0';
    }
}


int socks_load_config(const char *config_file, SocksConfig *config) {
    FILE *fp;
    char line[MAX_CONFIG_LINE];
    char *username, *password;
    int line_num = 0;
    
    if (!config_file) {
        return -1;
    }
    
    fp = fopen(config_file, "r");
    if (!fp) {
        printf("Warning: Could not open config file '%s'\n", config_file);
        return -1;
    }
    
    config->user_count = 0;
    config->auth_required = false;
    
    while (fgets(line, sizeof(line), fp) && config->user_count < MAX_USERS) {
        line_num++;
        
        /* Remove newline */
        char *newline = strchr(line, '\n');
        if (newline) *newline = '\0';
        
        /* Skip empty lines and comments */
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        
        /* Parse "username:password" format */
        username = line;
        password = strchr(line, ':');
        
        if (!password) {
            printf("Warning: Invalid format at line %d: '%s' (expected username:password)\n", 
                   line_num, line);
            continue;
        }
        
        *password = '\0';  /* Terminate username */
        password++;        /* Point to password */
        
        /* Trim whitespace */
        char *p = username + strlen(username) - 1;
        while (p >= username && (*p == ' ' || *p == '\t')) {
            *p = '\0';
            p--;
        }
        
        p = password + strlen(password) - 1;
        while (p >= password && (*p == ' ' || *p == '\t')) {
            *p = '\0';
            p--;
        }
        
        /* Skip leading whitespace */
        while (*username == ' ' || *username == '\t') username++;
        while (*password == ' ' || *password == '\t') password++;
        
        /* Validate lengths */
        if (strlen(username) == 0 || strlen(username) >= MAX_USERNAME_LEN) {
            printf("Warning: Username length invalid at line %d\n", line_num);
            continue;
        }
        
        if (strlen(password) == 0 || strlen(password) >= MAX_PASSWORD_LEN) {
            printf("Warning: Password length invalid at line %d\n", line_num);
            continue;
        }
        
        /* Add user */
        strncpy(config->users[config->user_count].username, username, MAX_USERNAME_LEN - 1);
        strncpy(config->users[config->user_count].password, password, MAX_PASSWORD_LEN - 1);
        config->users[config->user_count].username[MAX_USERNAME_LEN - 1] = '\0';
        config->users[config->user_count].password[MAX_PASSWORD_LEN - 1] = '\0';
        config->user_count++;
        config->auth_required = true;
    }
    
    fclose(fp);
    
    if (config->user_count == 0) {
        printf("Warning: No valid user entries found in config file\n");
        return -1;
    }
    
    printf("Loaded %d user(s) from config file\n", config->user_count);
    return 0;
}


int socks_add_user(SocksConfig *config, const char *username, const char *password) {
    if (!config || !username || !password) {
        return -1;
    }
    
    if (config->user_count >= MAX_USERS) {
        return -1;
    }
    
    strncpy(config->users[config->user_count].username, username, MAX_USERNAME_LEN - 1);
    strncpy(config->users[config->user_count].password, password, MAX_PASSWORD_LEN - 1);
    config->users[config->user_count].username[MAX_USERNAME_LEN - 1] = '\0';
    config->users[config->user_count].password[MAX_PASSWORD_LEN - 1] = '\0';
    config->user_count++;
    config->auth_required = true;
    
    return 0;
}


bool socks_validate_user(const SocksConfig *config, const char *username, const char *password) {
    if (!config || !username || !password) {
        return false;
    }
    
    /* If no users are configured, allow any credentials (fallback) */
    if (config->user_count == 0) {
        return true;
    }
    
    for (int i = 0; i < config->user_count; i++) {
        if (strcmp(config->users[i].username, username) == 0 &&
            strcmp(config->users[i].password, password) == 0) {
            return true;
        }
    }
    
    return false;
}


void socks_print_config(const SocksConfig *config) {
    if (!config) return;
    
    printf("SOCKS Configuration:\n");
    printf("  Version: %s\n", config->version == SOCKS_VERSION_5 ? "SOCKS5" : "SOCKS4");
    printf("  Auth Method: %s\n", config->auth_method == SOCKS_AUTH_NONE ? "None" : "Username/Password");
    printf("  Users: %d\n", config->user_count);
    
    for (int i = 0; i < config->user_count; i++) {
        printf("    %d: %s:%s\n", i + 1, 
               config->users[i].username, 
               config->users[i].password);
    }
}


int socks_connect_to_host(const char *host, int port) {
    struct addrinfo hints, *result, *rp;
    SOCKET sock = INVALID_SOCKET;
    char port_str[16];
    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    
    snprintf(port_str, sizeof(port_str), "%d", port);
    
    if (getaddrinfo(host, port_str, &hints, &result) != 0) {
        return -1;
    }
    
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == INVALID_SOCKET) {
            continue;
        }
        
        if (connect(sock, rp->ai_addr, rp->ai_addrlen) != SOCKET_ERROR) {
            break;
        }
        
        socks_close_socket(sock);
        sock = INVALID_SOCKET;
    }
    
    freeaddrinfo(result);
    return (sock == INVALID_SOCKET) ? -1 : (int)sock;
}


void socks_close_socket(SOCKET sock) {
    if (sock != INVALID_SOCKET) {
#ifdef _WIN32
        closesocket(sock);
#else
        close(sock);
#endif
    }
}


int socks5_create_server(int port, SocksAuthMethod auth_method) {
    SOCKET server_fd;
    struct sockaddr_in addr;
    int opt = 1;
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        return -1;
    }
    
    /* Set socket options */
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, 
                   (const char*)&opt, sizeof(opt)) < 0) {
        socks_close_socket(server_fd);
        return -1;
    }
    
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        socks_close_socket(server_fd);
        return -1;
    }
    
    if (listen(server_fd, 10) == SOCKET_ERROR) {
        socks_close_socket(server_fd);
        return -1;
    }
    
    g_config.auth_method = auth_method;
    return (int)server_fd;
}


int socks5_accept_client(int server_fd, SocksConfig *config) {
    SOCKET client_fd;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
    if (client_fd == INVALID_SOCKET) {
        return -1;
    }
    
    if (config) {
        *config = g_config;
    }
    
    return (int)client_fd;
}


int socks5_handle_connection(int client_fd, SocksConfig *config) {
    char dest_host[256];
    uint16_t dest_port;
    int result;
    
    /* Negotiate authentication */
    result = socks5_negotiate_auth(client_fd, config);
    if (result < 0) {
        return -1;
    }
    
    /* Handle the request */
    result = socks5_handle_request(client_fd, config, dest_host, &dest_port);
    if (result < 0) {
        return -1;
    }
    
    /* Connect to destination */
    SOCKET dest_fd = socks_connect_to_host(dest_host, dest_port);
    if (dest_fd == INVALID_SOCKET) {
        /* Send failure reply */
        unsigned char reply[] = {0x05, SOCKS5_REPLY_HOST_UNREACHABLE, 0x00, 
                                0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        send(client_fd, (char*)reply, sizeof(reply), 0);
        return -1;
    }
    
    /* Send success reply */
    unsigned char reply[] = {0x05, SOCKS5_REPLY_SUCCESS, 0x00, 
                            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    send(client_fd, (char*)reply, sizeof(reply), 0);
    
    /* Relay data between client and destination */
    int ret = socks5_relay_data(client_fd, dest_fd);
    socks_close_socket(dest_fd);
    return ret;
}


int socks5_negotiate_auth(int client_fd, SocksConfig *config) {
    unsigned char buffer[512];
    int len;
    
    /* Read the authentication negotiation message */
    len = recv(client_fd, (char*)buffer, sizeof(buffer), 0);
    if (len < 3) {
        return -1;
    }
    
    /* Check SOCKS version */
    if (buffer[0] != 0x05) {
        return -1;
    }
    
    int num_methods = buffer[1];
    if (len < 2 + num_methods) {
        return -1;
    }
    
    /* Select authentication method */
    unsigned char selected_method = SOCKS5_AUTH_NO_ACCEPTABLE;
    
    if (config->auth_method == SOCKS_AUTH_NONE) {
        /* Check if NONE is supported */
        for (int i = 0; i < num_methods; i++) {
            if (buffer[2 + i] == SOCKS5_AUTH_NONE) {
                selected_method = SOCKS5_AUTH_NONE;
                break;
            }
        }
    } else if (config->auth_method == SOCKS_AUTH_USERNAME_PASSWORD) {
        /* Check if USERNAME/PASSWORD is supported */
        for (int i = 0; i < num_methods; i++) {
            if (buffer[2 + i] == SOCKS5_AUTH_USERNAME_PASSWORD) {
                selected_method = SOCKS5_AUTH_USERNAME_PASSWORD;
                break;
            }
        }
    }
    
    /* Send selected method */
    buffer[0] = 0x05;
    buffer[1] = selected_method;
    if (send(client_fd, (char*)buffer, 2, 0) != 2) {
        return -1;
    }
    
    if (selected_method == SOCKS5_AUTH_NO_ACCEPTABLE) {
        return -1;
    }
    
    /* Handle username/password authentication */
    if (selected_method == SOCKS5_AUTH_USERNAME_PASSWORD) {
        len = recv(client_fd, (char*)buffer, sizeof(buffer), 0);
        if (len < 3) {
            return -1;
        }
        
        /* Format: [0x01][username_len][username][password_len][password] */
        if (buffer[0] != 0x01) {
            return -1;
        }
        
        int username_len = buffer[1];
        if (len < 2 + username_len + 1) {
            return -1;
        }
        
        char username[MAX_USERNAME_LEN] = {0};
        char password[MAX_PASSWORD_LEN] = {0};
        
        if (username_len > 0 && username_len < MAX_USERNAME_LEN) {
            memcpy(username, &buffer[2], username_len);
        }
        
        int password_len = buffer[2 + username_len];
        if (len < 3 + username_len + password_len) {
            return -1;
        }
        
        if (password_len > 0 && password_len < MAX_PASSWORD_LEN) {
            memcpy(password, &buffer[3 + username_len], password_len);
        }
        
        /* Validate credentials using the config */
        int auth_success = socks_validate_user(config, username, password) ? 0x00 : 0x01;
        
        if (!auth_success) {
            printf("Authentication failed for user: %s\n", username);
        } else {
            printf("Authentication successful for user: %s\n", username);
        }
        
        /* Send authentication status */
        buffer[0] = 0x01;
        buffer[1] = auth_success;
        if (send(client_fd, (char*)buffer, 2, 0) != 2) {
            return -1;
        }
        
        if (auth_success != 0x00) {
            return -1;
        }
        
        /* Store credentials in config */
        strncpy(config->username, username, sizeof(config->username) - 1);
        strncpy(config->password, password, sizeof(config->password) - 1);
    }
    
    return 0;
}

int socks5_handle_request(int client_fd, SocksConfig *config,
                         char *dest_host, uint16_t *dest_port) {
    unsigned char buffer[512];
    int len;
    
    len = recv(client_fd, (char*)buffer, sizeof(buffer), 0);
    if (len < 10) {
        return -1;
    }
    
    /* Check version */
    if (buffer[0] != 0x05) {
        return -1;
    }
    
    /* Check command */
    if (buffer[1] != SOCKS5_CMD_CONNECT) {
        /* Unsupported command */
        buffer[0] = 0x05;
        buffer[1] = SOCKS5_REPLY_COMMAND_NOT_SUPPORTED;
        send(client_fd, (char*)buffer, 10, 0);
        return -1;
    }
    
    /* Parse address */
    int addr_type = buffer[3];
    int addr_len = 0;
    int port_offset = 0;
    
    switch (addr_type) {
        case SOCKS5_ADDR_IPV4:
            addr_len = 4;
            port_offset = 4;
            snprintf(dest_host, 256, "%d.%d.%d.%d",
                    buffer[4], buffer[5], buffer[6], buffer[7]);
            break;
            
        case SOCKS5_ADDR_DOMAIN:
            if (len < 5) return -1;
            addr_len = buffer[4];
            port_offset = 5 + addr_len;
            if (port_offset + 2 > len) return -1;
            memcpy(dest_host, &buffer[5], addr_len);
            dest_host[addr_len] = '\0';
            break;
            
        case SOCKS5_ADDR_IPV6:
            addr_len = 16;
            port_offset = 4;
            /* For simplicity, we don't support IPv6 in this example */
            /* You can add IPv6 support here */
            return -1;
            
        default:
            buffer[0] = 0x05;
            buffer[1] = SOCKS5_REPLY_ADDRESS_TYPE_NOT_SUPPORTED;
            send(client_fd, (char*)buffer, 10, 0);
            return -1;
    }
    
    /* Extract port */
    if (port_offset + 2 > len) return -1;
    *dest_port = (buffer[port_offset] << 8) | buffer[port_offset + 1];
    
    return 0;
}

int socks5_relay_data(int src_fd, int dst_fd) {
    fd_set fds;
    char buffer[8192];
    int max_fd = (src_fd > dst_fd) ? src_fd : dst_fd;
    int bytes_read, bytes_written;
    int total_bytes = 0;
    
    while (1) {
        FD_ZERO(&fds);
        FD_SET(src_fd, &fds);
        FD_SET(dst_fd, &fds);
        
        if (select(max_fd + 1, &fds, NULL, NULL, NULL) < 0) {
            break;
        }
        
        if (FD_ISSET(src_fd, &fds)) {
            bytes_read = recv(src_fd, buffer, sizeof(buffer), 0);
            if (bytes_read <= 0) break;
            
            bytes_written = send(dst_fd, buffer, bytes_read, 0);
            if (bytes_written <= 0) break;
            total_bytes += bytes_written;
        }
        
        if (FD_ISSET(dst_fd, &fds)) {
            bytes_read = recv(dst_fd, buffer, sizeof(buffer), 0);
            if (bytes_read <= 0) break;
            
            bytes_written = send(src_fd, buffer, bytes_read, 0);
            if (bytes_written <= 0) break;
            total_bytes += bytes_written;
        }
    }
    
    return total_bytes;
}

int socks4_create_server(int port) {
    SOCKET server_fd;
    struct sockaddr_in addr;
    int opt = 1;
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        return -1;
    }
    
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   (const char*)&opt, sizeof(opt)) < 0) {
        socks_close_socket(server_fd);
        return -1;
    }
    
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        socks_close_socket(server_fd);
        return -1;
    }
    
    if (listen(server_fd, 10) == SOCKET_ERROR) {
        socks_close_socket(server_fd);
        return -1;
    }
    
    return (int)server_fd;
}


int socks4_accept_client(int server_fd) {
    SOCKET client_fd;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
    if (client_fd == INVALID_SOCKET) {
        return -1;
    }
    
    return (int)client_fd;
}


int socks4_handle_connection(int client_fd) {
    char dest_host[256];
    uint16_t dest_port;
    
    int result = socks4_handle_request(client_fd, dest_host, &dest_port);
    if (result < 0) {
        return -1;
    }
    
    /* Connect to destination */
    SOCKET dest_fd = socks_connect_to_host(dest_host, dest_port);
    if (dest_fd == INVALID_SOCKET) {
        /* Send failure reply */
        unsigned char reply[] = {0x00, SOCKS4_REPLY_FAILURE, 0x00, 0x00, 
                                0x00, 0x00, 0x00, 0x00};
        send(client_fd, (char*)reply, sizeof(reply), 0);
        return -1;
    }
    
    /* Send success reply */
    unsigned char reply[] = {0x00, SOCKS4_REPLY_SUCCESS, 0x00, 0x00,
                            0x00, 0x00, 0x00, 0x00};
    send(client_fd, (char*)reply, sizeof(reply), 0);
    
    /* Relay data */
    int ret = socks5_relay_data(client_fd, dest_fd);
    socks_close_socket(dest_fd);
    return ret;
}

int socks4_handle_request(int client_fd, char *dest_host, uint16_t *dest_port) {
    unsigned char buffer[512];
    int len;
    
    len = recv(client_fd, (char*)buffer, sizeof(buffer), 0);
    if (len < 9) {
        return -1;
    }
    
    /* Check version (should be 4) */
    if (buffer[0] != 0x04) {
        return -1;
    }
    
    /* Check command */
    if (buffer[1] != SOCKS4_CMD_CONNECT) {
        return -1;
    }
    
    /* Parse port and IP */
    *dest_port = (buffer[2] << 8) | buffer[3];
    uint32_t ip = (buffer[4] << 24) | (buffer[5] << 16) | 
                  (buffer[6] << 8) | buffer[7];
    
    /* Parse user ID (null-terminated) */
    char user_id[256] = {0};
    int pos = 8;
    while (pos < len && buffer[pos] != 0 && pos < 255) {
        user_id[pos - 8] = buffer[pos];
        pos++;
    }
    
    if (pos >= len || buffer[pos] != 0) {
        return -1;
    }
    
    /* Determine destination host */
    if (ip == 0) {
        /* Domain name follows (SOCKS4a) */
        pos++; /* Skip null terminator */
        int host_len = 0;
        while (pos + host_len < len && buffer[pos + host_len] != 0 && 
               host_len < 255) {
            host_len++;
        }
        
        if (host_len == 0 || pos + host_len >= len) {
            return -1;
        }
        
        memcpy(dest_host, &buffer[pos], host_len);
        dest_host[host_len] = '\0';
    } else {
        /* Convert IP to string */
        struct in_addr addr;
        addr.s_addr = ip;
        char *ip_str = inet_ntoa(addr);
        strcpy(dest_host, ip_str);
    }
    
    /* Store user ID in global config for reference */
    strncpy(g_config.username, user_id, sizeof(g_config.username) - 1);
    
    return 0;
}


int socks5_connect(const char *proxy_host, int proxy_port,
                   const char *dest_host, int dest_port,
                   const char *username, const char *password) {
    SOCKET sock;
    unsigned char buffer[512];
    int len;
    
    /* Connect to proxy */
    sock = socks_connect_to_host(proxy_host, proxy_port);
    if (sock == INVALID_SOCKET) {
        return -1;
    }
    
    /* Send authentication negotiation */
    buffer[0] = 0x05; /* SOCKS5 */
    if (username && password) {
        buffer[1] = 0x02; /* Number of methods */
        buffer[2] = SOCKS5_AUTH_NONE;
        buffer[3] = SOCKS5_AUTH_USERNAME_PASSWORD;
        len = 4;
    } else {
        buffer[1] = 0x01; /* Number of methods */
        buffer[2] = SOCKS5_AUTH_NONE;
        len = 3;
    }
    
    if (send(sock, (char*)buffer, len, 0) != len) {
        socks_close_socket(sock);
        return -1;
    }
    
    /* Read selected method */
    if (recv(sock, (char*)buffer, 2, 0) != 2) {
        socks_close_socket(sock);
        return -1;
    }
    
    if (buffer[0] != 0x05) {
        socks_close_socket(sock);
        return -1;
    }
    
    /* Handle authentication */
    if (buffer[1] == SOCKS5_AUTH_USERNAME_PASSWORD) {
        if (!username || !password) {
            socks_close_socket(sock);
            return -1;
        }
        
        int u_len = strlen(username);
        int p_len = strlen(password);
        
        buffer[0] = 0x01;
        buffer[1] = u_len;
        memcpy(&buffer[2], username, u_len);
        buffer[2 + u_len] = p_len;
        memcpy(&buffer[3 + u_len], password, p_len);
        
        len = 3 + u_len + p_len;
        
        if (send(sock, (char*)buffer, len, 0) != len) {
            socks_close_socket(sock);
            return -1;
        }
        
        if (recv(sock, (char*)buffer, 2, 0) != 2) {
            socks_close_socket(sock);
            return -1;
        }
        
        if (buffer[1] != 0x00) {
            socks_close_socket(sock);
            return -1;
        }
    } else if (buffer[1] != SOCKS5_AUTH_NONE) {
        socks_close_socket(sock);
        return -1;
    }
    
    /* Send CONNECT request */
    buffer[0] = 0x05;
    buffer[1] = SOCKS5_CMD_CONNECT;
    buffer[2] = 0x00; /* Reserved */
    
    /* Use domain name for destination */
    int dest_len = strlen(dest_host);
    buffer[3] = SOCKS5_ADDR_DOMAIN;
    buffer[4] = dest_len;
    memcpy(&buffer[5], dest_host, dest_len);
    
    /* Port */
    buffer[5 + dest_len] = (dest_port >> 8) & 0xFF;
    buffer[6 + dest_len] = dest_port & 0xFF;
    
    len = 7 + dest_len;
    
    if (send(sock, (char*)buffer, len, 0) != len) {
        socks_close_socket(sock);
        return -1;
    }
    
    /* Read response */
    if (recv(sock, (char*)buffer, 10, 0) < 4) {
        socks_close_socket(sock);
        return -1;
    }
    
    if (buffer[0] != 0x05 || buffer[1] != SOCKS5_REPLY_SUCCESS) {
        socks_close_socket(sock);
        return -1;
    }
    
    return (int)sock;
}




int socks4_connect(const char *proxy_host, int proxy_port,
                   const char *dest_host, int dest_port,
                   const char *user_id) {
    SOCKET sock;
    unsigned char buffer[512];
    int len;
    struct in_addr addr;
    uint32_t ip_addr;
    
    /* Connect to proxy */
    sock = socks_connect_to_host(proxy_host, proxy_port);
    if (sock == INVALID_SOCKET) {
        return -1;
    }
    
    /* Prepare SOCKS4 request */
    buffer[0] = 0x04; /* SOCKS4 */
    buffer[1] = SOCKS4_CMD_CONNECT;
    buffer[2] = (dest_port >> 8) & 0xFF;
    buffer[3] = dest_port & 0xFF;
    
    /* Try to resolve destination to IP */
    if (inet_pton(AF_INET, dest_host, &addr) == 1) {
        ip_addr = addr.s_addr;
    } else {
        /* SOCKS4a: use 0.0.0.1 and send domain name */
        ip_addr = htonl(0x00000001);
    }
    
    memcpy(&buffer[4], &ip_addr, 4);
    
    /* Add user ID */
    if (user_id) {
        strcpy((char*)&buffer[8], user_id);
        len = 8 + strlen(user_id) + 1;
    } else {
        buffer[8] = 0;
        len = 9;
    }
    
    /* For SOCKS4a, add domain name after null terminator */
    if (ip_addr == htonl(0x00000001)) {
        strcpy((char*)&buffer[len], dest_host);
        len += strlen(dest_host) + 1;
    }
    
    if (send(sock, (char*)buffer, len, 0) != len) {
        socks_close_socket(sock);
        return -1;
    }
    
    /* Read response */
    if (recv(sock, (char*)buffer, 8, 0) != 8) {
        socks_close_socket(sock);
        return -1;
    }
    
    if (buffer[0] != 0x00 || buffer[1] != SOCKS4_REPLY_SUCCESS) {
        socks_close_socket(sock);
        return -1;
    }
    
    return (int)sock;
}