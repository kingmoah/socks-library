#ifndef SOCKS_H
#define SOCKS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <unistd.h>
    #define SOCKET int
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR (-1)
#endif

#define SOCKS4_PORT 1080
#define SOCKS5_PORT 1080
#define MAX_USERS 100
#define MAX_USERNAME_LEN 64
#define MAX_PASSWORD_LEN 128
#define MAX_CONFIG_LINE 256

/* SOCKS5 Command Codes */
#define SOCKS5_CMD_CONNECT 0x01
#define SOCKS5_CMD_BIND 0x02
#define SOCKS5_CMD_UDP_ASSOCIATE 0x03

/* SOCKS5 Address Types */
#define SOCKS5_ADDR_IPV4 0x01
#define SOCKS5_ADDR_DOMAIN 0x03
#define SOCKS5_ADDR_IPV6 0x04

/* SOCKS5 Authentication Methods */
#define SOCKS5_AUTH_NONE 0x00
#define SOCKS5_AUTH_USERNAME_PASSWORD 0x02
#define SOCKS5_AUTH_NO_ACCEPTABLE 0xFF

/* SOCKS5 Reply Codes */
#define SOCKS5_REPLY_SUCCESS 0x00
#define SOCKS5_REPLY_GENERAL_FAILURE 0x01
#define SOCKS5_REPLY_CONNECTION_NOT_ALLOWED 0x02
#define SOCKS5_REPLY_NETWORK_UNREACHABLE 0x03
#define SOCKS5_REPLY_HOST_UNREACHABLE 0x04
#define SOCKS5_REPLY_CONNECTION_REFUSED 0x05
#define SOCKS5_REPLY_TTL_EXPIRED 0x06
#define SOCKS5_REPLY_COMMAND_NOT_SUPPORTED 0x07
#define SOCKS5_REPLY_ADDRESS_TYPE_NOT_SUPPORTED 0x08

/* SOCKS4 Command Codes */
#define SOCKS4_CMD_CONNECT 0x01
#define SOCKS4_CMD_BIND 0x02

/* SOCKS4 Reply Codes */
#define SOCKS4_REPLY_SUCCESS 0x5A
#define SOCKS4_REPLY_FAILURE 0x5B
#define SOCKS4_REPLY_IDENTD_FAILURE 0x5C
#define SOCKS4_REPLY_USER_IDENT_FAILURE 0x5D

typedef enum {
    SOCKS_VERSION_4,
    SOCKS_VERSION_5
} SocksVersion;

typedef enum {
    SOCKS_AUTH_NONE,
    SOCKS_AUTH_USERNAME_PASSWORD
} SocksAuthMethod;

typedef struct {
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
} UserCredentials;

typedef struct {
    SocksVersion version;
    SocksAuthMethod auth_method;
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
    UserCredentials users[MAX_USERS];
    int user_count;
    bool auth_required;
} SocksConfig;

/* Function prototypes */
int socks_init(void);
void socks_cleanup(void);

/* Configuration functions */
int socks_load_config(const char *config_file, SocksConfig *config);
int socks_add_user(SocksConfig *config, const char *username, const char *password);
bool socks_validate_user(const SocksConfig *config, const char *username, const char *password);
void socks_print_config(const SocksConfig *config);

/* SOCKS5 Server Functions */
int socks5_create_server(int port, SocksAuthMethod auth_method);
int socks5_accept_client(int server_fd, SocksConfig *config);
int socks5_handle_connection(int client_fd, SocksConfig *config);
int socks5_negotiate_auth(int client_fd, SocksConfig *config);
int socks5_handle_request(int client_fd, SocksConfig *config, 
                         char *dest_host, uint16_t *dest_port);
int socks5_relay_data(int src_fd, int dst_fd);

/* SOCKS4 Server Functions */
int socks4_create_server(int port);
int socks4_accept_client(int server_fd);
int socks4_handle_connection(int client_fd);
int socks4_handle_request(int client_fd, char *dest_host, 
                         uint16_t *dest_port);

/* SOCKS5 Client Functions */
int socks5_connect(const char *proxy_host, int proxy_port, 
                   const char *dest_host, int dest_port,
                   const char *username, const char *password);

/* SOCKS4 Client Functions */
int socks4_connect(const char *proxy_host, int proxy_port,
                   const char *dest_host, int dest_port,
                   const char *user_id);

/* Utility functions */
void socks_set_auth_credentials(const char *username, const char *password);
int socks_connect_to_host(const char *host, int port);
void socks_close_socket(SOCKET sock);

#endif