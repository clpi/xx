.PHONY: all build run clean setup test lint fmt

BIN := bin/roguelite
SRC := $(shell find src -name '*.c')
OBJ := $(patsubst src/%.c,build/%.o,$(SRC))
CFLAGS := -std=c11 -Wall -Wextra -O2

# Enable/disable ncurses linking; enabled by default.
WITH_NCURSES ?= 1

# Discover ncurses flags via pkg-config; fallback to -lncurses if not available.
ifeq ($(WITH_NCURSES),1)
NCURSES_CFLAGS := $(shell sh -c "command -v pkg-config >/dev/null 2>&1 && (pkg-config --cflags ncursesw 2>/dev/null || pkg-config --cflags ncurses 2>/dev/null) || echo")
NCURSES_LDLIBS := $(shell sh -c "command -v pkg-config >/dev/null 2>&1 && (pkg-config --libs ncursesw 2>/dev/null || pkg-config --libs ncurses 2>/dev/null) || echo -lncurses")
CFLAGS += $(NCURSES_CFLAGS)
LDFLAGS += $(NCURSES_LDLIBS)
endif

all: build

build: $(BIN)

$(BIN): $(OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

run: build
	$(BIN)

clean:
	rm -rf build $(BIN)

setup:
	@echo "Ensure a C compiler and ncurses dev headers are installed."
	@echo "Debian/Ubuntu: sudo apt-get install build-essential libncurses-dev"
	@echo "Fedora: sudo dnf install @development-tools ncurses-devel"
	@echo "macOS (Homebrew): brew install ncurses"
	@echo "Disable ncurses for local build with: make WITH_NCURSES=0 build"

test:
	@echo "No tests yet."

lint:
	@echo "Run your preferred C linter (e.g., clang-tidy) if available."

fmt:
	@command -v clang-format >/dev/null 2>&1 && \
	  clang-format -i $$(find src -name '*.c' -o -name '*.h') || \
	  echo "clang-format not found; skipping."
