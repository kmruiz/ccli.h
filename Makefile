test: build/test
	./build/test

build/test: build ccli.test.c ccli.h
	gcc -Werror -Wall -Wpedantic ccli.test.c -o build/test

build:
	mkdir -p build

