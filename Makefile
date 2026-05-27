CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
CPPFLAGS ?= -Iinclude

ifeq ($(OS),Windows_NT)
MKDIR_BUILD = powershell -NoProfile -Command "New-Item -ItemType Directory -Force build | Out-Null"
CLEAN_BUILD = powershell -NoProfile -Command "if (Test-Path build) { Remove-Item -Recurse -Force build }"
else
MKDIR_BUILD = mkdir -p build
CLEAN_BUILD = rm -rf build
endif

.PHONY: all test examples clean

all: build/libringbuffer.a

build:
	$(MKDIR_BUILD)

build/ringbuffer.o: src/ringbuffer.c include/ringbuffer.h include/rb_arch.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c src/ringbuffer.c -o $@

build/libringbuffer.a: build/ringbuffer.o
	$(AR) rcs $@ $^

build/test_ringbuffer: tests/test_ringbuffer.c build/libringbuffer.a | build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ringbuffer.c build/libringbuffer.a -o $@

build/test_ringbuffer_threads: tests/test_ringbuffer_threads.c build/libringbuffer.a | build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ringbuffer_threads.c build/libringbuffer.a -pthread -o $@

build/spsc_example: examples/spsc_example.c build/libringbuffer.a | build
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/spsc_example.c build/libringbuffer.a -pthread -o $@

build/spmc_example: examples/spmc_example.c build/libringbuffer.a | build
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/spmc_example.c build/libringbuffer.a -pthread -o $@

build/mpmc_example: examples/mpmc_example.c build/libringbuffer.a | build
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/mpmc_example.c build/libringbuffer.a -pthread -o $@

examples: build/spsc_example build/spmc_example build/mpmc_example

test: build/test_ringbuffer build/test_ringbuffer_threads
	./build/test_ringbuffer
	./build/test_ringbuffer_threads

clean:
	$(CLEAN_BUILD)
