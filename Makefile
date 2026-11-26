CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS ?=

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/mips_simulator
TEST_BIN  := $(BUILD_DIR)/mips_tests

CORE_SRCS := \
	src/encoder.c \
	src/executors.c \
	src/instructions.c \
	src/label.c \
	src/memory.c \
	src/parser.c \
	src/register.c \
	src/validator.c

APP_SRCS  := src/main.c src/menu.c
TEST_SRCS := tests/test_simulator.c

CORE_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(CORE_SRCS))
APP_OBJS  := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(APP_SRCS))

.PHONY: all test clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(CORE_OBJS) $(APP_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(TEST_BIN): $(CORE_OBJS) $(TEST_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CORE_OBJS) $(TEST_SRCS) -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)
