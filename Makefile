.PHONY: all
all: bin
	gcc $(shell find src/ -name "*.c") -Iinclude/ -o bin/sysinfo

.PHONY: bin
bin:
	mkdir -p bin/
