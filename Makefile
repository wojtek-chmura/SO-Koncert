CC      := gcc
CFLAGS  := -std=c11 -D_XOPEN_SOURCE=700 -Wall -Wextra -Wpedantic -O2 -Iinclude
LDFLAGS := -pthread

BIN_DIR := bin
LOG_DIR := logs

.PHONY: all dirs check clean

all: dirs check

dirs:
	@mkdir -p $(BIN_DIR) $(LOG_DIR)

check: dirs
	@printf '#include "common.h"\nint main(void) { return 0; }\n' | $(CC) $(CFLAGS) -x c -fsyntax-only -
	@echo "common.h skompilowal sie poprawnie."

clean:
	rm -rf $(BIN_DIR)