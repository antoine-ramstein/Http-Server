CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
OBJS = http.o

all: $(OBJS)

http.o:
	$(CC) $(CFLAGS) -c http.c -o http.o

clean:
	rm -f $(OBJS) 

