CC     := gcc
CFLAGS := -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Werror -g -Iinclude
BUILD  := build

CORE_SRC   := $(wildcard src/core/*.c)
CLIENT_SRC := $(wildcard src/client/*.c)
HEADERS    := $(wildcard include/*.h)
TEST_BIN   := $(patsubst tests/%.c,$(BUILD)/%,$(wildcard tests/test_*.c))

.PHONY: all test clean

all: $(BUILD)/atalaya

$(BUILD)/atalaya: $(CLIENT_SRC) $(CORE_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

$(BUILD)/test_%: tests/test_%.c $(CORE_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test: $(TEST_BIN)
	@for t in $^; do ./$$t || exit 1; done

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)