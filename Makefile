CC     := gcc
CFLAGS := -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Werror -g -Iinclude
BUILD  := build
PREFIX ?= /usr/local

CORE_SRC   := $(wildcard src/core/*.c)
CLIENT_SRC := $(wildcard src/client/*.c)
DAEMON_SRC := $(wildcard src/daemon/*.c)
# El demonio sin su main: así las pruebas pueden usar sus módulos.
DAEMON_LIB := $(filter-out src/daemon/main.c,$(DAEMON_SRC))
HEADERS    := $(wildcard include/*.h)
TEST_BIN   := $(patsubst tests/%.c,$(BUILD)/%,$(wildcard tests/test_*.c))

VALGRIND := valgrind -q --leak-check=full --error-exitcode=1 \
            --suppressions=valgrind/ncurses.supp

.PHONY: all test memcheck install clean

all: $(BUILD)/atalaya $(BUILD)/atalayad

$(BUILD)/atalaya: $(CLIENT_SRC) $(CORE_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ -lncurses

$(BUILD)/atalayad: $(DAEMON_SRC) $(CORE_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

$(BUILD)/test_%: tests/test_%.c $(CORE_SRC) $(DAEMON_LIB) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test: $(TEST_BIN)
	@for t in $^; do ./$$t || exit 1; done

# Pruebas y una ejecución real del cliente bajo Valgrind.
memcheck: $(TEST_BIN) $(BUILD)/atalaya
	@for t in $(TEST_BIN); do $(VALGRIND) ./$$t > /dev/null || exit 1; done
	@$(VALGRIND) ./$(BUILD)/atalaya -1 config/atalaya.conf > /dev/null
	@echo "memcheck: OK"

install: all
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(BUILD)/atalaya $(BUILD)/atalayad $(DESTDIR)$(PREFIX)/bin

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
