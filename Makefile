# =============================================================================
# Variables

# Build tools
NASM = nasm
CC = gcc
FLAGS = -std=c99 -m32 -O0 -ffreestanding -no-pie -fno-pie -mno-sse -fno-stack-protector
SOURCES = $(wildcard src/*.c)
KERNEL_SIZE_PARAM = 8192
N = 4
GIGABYTE = 0x40000000
MEMORY = $(shell echo $$(($(N) * $(GIGABYTE) - 1)))

BIN_FLAG = -f bin
ELF_FLAG = -felf
# =============================================================================
# Tasks

all: clean build test

build: c_compilation asm_compilation linking reduce_elf os.img

clean:
	rm -f *.img
	rm -rf .tmp
	mkdir .tmp

test: build
	qemu-system-i386 -cpu pentium2 -m $(N)g -fda os.img -monitor stdio -device VGA

debug: build
	qemu-system-i386 -cpu pentium2 -m $(N)g -fda os.img -monitor stdio -device VGA -s -S &
	gdb

.PHONY: all build clean test debug

c_compilation: $(SOURCES) src/utils.asm
	$(NASM) $(ELF_FLAG) src/utils.asm -o .tmp/utils.o
	$(CC) $(FLAGS) -DDEBUG -DGIGS=$(MEMORY) -r $(SOURCES) .tmp/utils.o -o .tmp/kernel.o

asm_compilation: src/boot.asm
	$(eval KERNEL_SIZE := $(shell wc -c < .tmp/kernel.o | tr -d ' '))
	$(NASM) $(ELF_FLAG) -DKERNEL_SIZE=$(KERNEL_SIZE) src/boot.asm -o .tmp/boot.o

linking: .tmp/boot.o .tmp/kernel.o
	ld -m elf_i386 .tmp/boot.o .tmp/kernel.o -T ./linker/link.ld -o .tmp/os.elf

reduce_elf: .tmp/os.elf
	objcopy -I elf32-i386 -O binary .tmp/os.elf .tmp/os.bin

os.img: .tmp/os.bin
	dd if=/dev/zero of=os.img bs=1024 count=1440
	dd if=.tmp/os.bin of=os.img conv=notrunc