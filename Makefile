# Makefile (updated)
CC = gcc
CFLAGS = -Wall -O2 -g
LDFLAGS = 

# Platform-specific settings
UNAME := $(shell uname)
ifeq ($(UNAME), Windows)
    LDFLAGS += -lws2_32
endif

all: socks_server socks_client

socks_server: example_server.o socks.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

socks_client: example_client.o socks.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c socks.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o socks_server socks_client

test: socks_server socks_client
	@echo "Starting server with config file..."
	./socks_server -c socks.conf -a passwd &
	@sleep 2
	@echo "Testing client with authentication..."
	./socks_client localhost 1080 example.com 80 -u testuser -p securepass
	@pkill socks_server

test_noauth: socks_server socks_client
	@echo "Starting server without authentication..."
	./socks_server &
	@sleep 2
	@echo "Testing client without authentication..."
	./socks_client localhost 1080 example.com 80
	@pkill socks_server

.PHONY: all clean test test_noauth