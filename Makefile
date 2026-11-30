# Builds every .c file into its own executable under build/
#   make            build everything
#   make list       show every program that can be built
#   make clean      remove build/
# Needs Linux (or WSL on Windows): the programs use POSIX system calls.

CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -pedantic -O2 $(EXTRA_FLAGS)
LDLIBS  := -pthread -lrt

SOURCES := $(shell find . -name '*.c' -not -path './build/*' | sort)
TARGETS := $(patsubst ./%.c,build/%,$(SOURCES))

.PHONY: all list clean

all: $(TARGETS)

build/%: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

list:
	@printf '%s\n' $(TARGETS)

clean:
	rm -rf build
