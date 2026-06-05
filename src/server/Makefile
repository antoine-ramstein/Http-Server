CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
OBJS = echo_server.o

all: $(OBJS)

echo_server.o:
	$(CC) $(CFLAGS) -c echo_server.c -o echo_server.o

clean:
	rm -f $(OBJS)
