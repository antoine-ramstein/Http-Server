CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
TARGET = httpd
OBJS = main.o utils/string/string.o config/config.o daemon/daemon.o server/echo_server.o logger/logger.o http/http.o

.PHONY: all clean utils config daemon server logger http

all: $(TARGET)

utils:
	make -C utils

config:
	make -C config

daemon:
	make -C daemon

server:
	make -C server

logger:
	make -C logger

http:
	make -C http

main.o: main.c
	$(CC) $(CFLAGS) -c main.c -o main.o

$(TARGET): utils config daemon server logger http main.o
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

clean:
	rm -f $(TARGET) main.o
	make -C utils clean
	make -C config clean
	make -C daemon clean
	make -C server clean
	make -C logger clean
	make -C http clean
