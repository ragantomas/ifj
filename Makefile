CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g
TARGET = ifj26
SRC = $(wildcard src/*.c)
OBJ = $(patsubst %.c, %.o, $(SRC))

.PHONY: all clean
all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)