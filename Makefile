CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g
TARGET = ifj26
HDR = $(wildcard src/*.h)
SRC = $(wildcard src/*.c)
OBJ = $(patsubst %.c, %.o, $(SRC))

.PHONY: all build clean format check build-check
all: build

build: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

format: 
	clang-format -i --style=file $(SRC) $(HDR)

check:
	clang-format --dry-run --Werror --style=left $(SRC) $(HDR)
	cppcheck --enable=warning,style,performance,portability --std=c11 --suppress=missingIncludeSystem src/

build-check: check build

clean:
	rm -f $(OBJ) $(TARGET)