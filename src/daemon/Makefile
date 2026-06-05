CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
OBJS = daemon.o

all: $(OBJS)

daemon.o:
	$(CC) $(CFLAGS) -c daemon.c -o daemon.o

clean:
	rm -f $(OBJS)
