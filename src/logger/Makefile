CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
OBJS = logger.o

all: $(OBJS)

logger.o:
	$(CC) $(CFLAGS) -c logger.c -o logger.o

clean:
	rm -f $(OBJS)
