CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Werror -pedantic
CPPFLAGS ?= -Iinclude
BUILD   := build
TARGET  := $(BUILD)/test_arena
SOURCES := src/arena.c tests/test_arena.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SOURCES) include/arena.h | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(SOURCES)

$(BUILD):
	mkdir -p $(BUILD)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD)
