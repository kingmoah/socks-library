# SOCKS4/SOCKS5 Library in C

A lightweight SOCKS4/SOCKS5 proxy library with authentication support.

## Quick Start

### Build

#### Linux/macOS
```bash
make
```

#### Windows (MinGW)
```bash
mingw32-make
```

#### Manual Build
```bash
# Linux/macOS
gcc -Wall -O2 -c socks.c example_server.c example_client.c
gcc -o socks_server example_server.o socks.o
gcc -o socks_client example_client.o socks.o

# Windows
gcc -Wall -O2 -c socks.c example_server.c example_client.c -lws2_32
gcc -o socks_server.exe example_server.o socks.o -lws2_32
gcc -o socks_client.exe example_client.o socks.o -lws2_32
```

## Server Usage

### Start Server
```bash
# No authentication
./socks_server -p 1080

# With authentication
./socks_server -c socks.conf -a passwd -p 1080
```

### Configuration File (socks.conf)
```
# Format: username:password
admin:admin123
testuser:securepass
```

## Client Usage

### SOCKS5
```bash
# With authentication
./socks_client localhost 1080 example.com 80 -u testuser -p securepass

# Without authentication
./socks_client localhost 1080 example.com 80
```

### SOCKS4
```bash
./socks_client localhost 1080 example.com 80 -4 -u myuser
```

## Code Examples

### Server
```c
#include "socks.h"

int main() {
    SocksConfig config;
    
    socks_init();
    
    // Load config
    memset(&config, 0, sizeof(config));
    socks_load_config("socks.conf", &config);
    
    // Create server
    int server = socks5_create_server(1080, SOCKS_AUTH_USERNAME_PASSWORD);
    
    // Accept connections
    while (1) {
        int client = socks5_accept_client(server, &config);
        if (client >= 0) {
            socks5_handle_connection(client, &config);
            socks_close_socket(client);
        }
    }
    
    socks_cleanup();
    return 0;
}
```

### Client
```c
#include "socks.h"

int main() {
    socks_init();
    
    // Connect via SOCKS5
    int sock = socks5_connect("127.0.0.1", 1080, 
                              "example.com", 80,
                              "testuser", "securepass");
    
    if (sock >= 0) {
        // Use socket normally
        send(sock, "GET / HTTP/1.1\r\n\r\n", ...);
        char buf[4096];
        recv(sock, buf, sizeof(buf), 0);
        socks_close_socket(sock);
    }
    
    socks_cleanup();
    return 0;
}
```

## API Reference

### Initialization
```c
int socks_init(void);
void socks_cleanup(void);
```

### Configuration
```c
int socks_load_config(const char *file, SocksConfig *config);
int socks_add_user(SocksConfig *config, const char *user, const char *pass);
bool socks_validate_user(const SocksConfig *config, const char *user, const char *pass);
```

### Server Functions
```c
int socks5_create_server(int port, SocksAuthMethod auth);
int socks5_accept_client(int server_fd, SocksConfig *config);
int socks5_handle_connection(int client_fd, SocksConfig *config);

int socks4_create_server(int port);
int socks4_accept_client(int server_fd);
int socks4_handle_connection(int client_fd);
```

### Client Functions
```c
int socks5_connect(const char *proxy, int port, const char *host, 
                   int dest_port, const char *user, const char *pass);
int socks4_connect(const char *proxy, int port, const char *host,
                   int dest_port, const char *user_id);
```

### Utilities
```c
int socks_connect_to_host(const char *host, int port);
void socks_close_socket(SOCKET sock);
```

## Testing

### Run Tests
```bash
# Test with authentication
make test

# Test without authentication  
make test_noauth
```

### Test with curl
```bash
curl --socks5-hostname localhost:1080 \
     --proxy-user testuser:securepass \
     https://example.com
```

### Clean
```bash
make clean
```

## Platform Notes

### Windows
- Requires Winsock (link with `-lws2_32`)
- Use `closesocket()` instead of `close()`
- SOCKET type instead of int

### Linux/macOS
- Standard POSIX sockets
- Use `close()` for sockets
- No additional libraries needed

## Configuration

The server uses a simple text file for user authentication:

```
# Comments start with #
user1:password1
user2:password2
```

Set file permissions for security:
```bash
chmod 600 socks.conf
```

## Troubleshooting

**Connection refused:**
- Check if server is running: `ps aux | grep socks_server`
- Verify port: `netstat -an | grep 1080`

**Auth failed:**
- Verify credentials in config file
- Server must be started with `-a passwd`

**Port in use:**
```bash
# Find process using port
lsof -i :1080
kill -9 <PID>
```

## License

MIT License - See LICENSE file for details.
