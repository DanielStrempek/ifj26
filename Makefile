CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g
TARGET = ifj26

SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)
HDRS = $(wildcard *.h)

.PHONY: all clean format

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $(@:.o=.c)

clean:
	rm -f $(OBJS) $(TARGET)

format:
	clang-format -i --style=WebKit $(SRCS) $(HDRS)
