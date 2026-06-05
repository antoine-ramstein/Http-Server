CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
OBJS = string/string.o


all: $(OBJS)

string/string.o: string/string.c string/string.h
	$(CC) $(CFLAGS) -c string/string.c -o string/string.o

clean:
	rm -f $(OBJS)
