CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror
all: build/shell
build/shell: src/shell.c
	mkdir -p build
	$(CC) $(CFLAGS) src/shell.c -o $@
test: all
	python3 -m unittest discover -s tests -v
clean:
	rm -rf build
.PHONY: all test clean
