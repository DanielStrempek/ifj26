CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g
TARGET = ifj26

SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)
HDRS = $(wildcard *.h)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)