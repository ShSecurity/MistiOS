CC = gcc
LD = ld
CFLAGS = -m32 -std=gnu11 -O2 -g -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -mno-sse -mno-mmx -msoft-float -Wall -Wextra -Werror
QEMU ?= qemu-system-i386
.PHONY: all run test clean
all: build/mistios.elf
build:
	mkdir -p build
build/boot.o: src/boot.S | build
	$(CC) -m32 -c $< -o $@
build/kernel.o: src/kernel.c src/vfs.inc | build
	$(CC) $(CFLAGS) -c $< -o $@
build/mistios.elf: build/boot.o build/kernel.o src/link.ld
	$(LD) -m elf_i386 -T src/link.ld -o $@ build/boot.o build/kernel.o
run: all
	QEMU="$(QEMU)" sh ./ejecutar.sh
test: all
	QEMU="$(QEMU)" python3 tests/qemu_test.py
	QEMU="$(QEMU)" python3 tests/vfs_test.py
clean:
	rm -f build/*.o build/*.elf
