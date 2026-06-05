CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
OBJS = config.o

all: $(OBJS)

config.o:
	$(CC) $(CFLAGS) -c config.c -o config.o

clean:
	rm -f $(OBJS) 
