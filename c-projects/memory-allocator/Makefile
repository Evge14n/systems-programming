CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
TARGET = test_allocator

all: $(TARGET)

$(TARGET): test_allocator.c allocator.c allocator.h
	$(CC) $(CFLAGS) -o $@ test_allocator.c allocator.c -lpthread

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all test clean
