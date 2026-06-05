CC = gcc
CFLAGS = -std=c99 -Werror -Wall -Wextra -Wvla -pedantic
TARGET = httpd

all: httpd

$(TARGET):
	make -C src
	cp src/$(TARGET) .

check: $(TARGET)
	cp $(TARGET) tests
	make -C tests

clean:
	make -C src clean
	rm -f $(TARGET)
	make -C tests clean
