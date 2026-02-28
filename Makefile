# Makefile for MiniShell

CC = gcc
CFLAGS = -Wall -Wextra -std=c99
TARGET = minishell
SRC = minishell.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
