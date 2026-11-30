CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
.PHONY: test clean
test: build/test_tssi
	./build/test_tssi
build/test_tssi: src/tssi.c tests/test_tssi.c include/tssi.h
	mkdir -p build
	$(CC) $(CFLAGS) -Iinclude src/tssi.c tests/test_tssi.c -o $@
clean:
	rm -rf build
