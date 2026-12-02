# Makefile for Worksheet 2 (Tiny OS, parts 1 and 2)
# Recipe lines MUST start with a real TAB.

# loader.o MUST be first so the multiboot header is at the start of .text
OBJECTS = source/loader.o \
	source/functions.o \
	source/kmain.o \
	source/kstring.o \
	source/fb_test.o \
	source/terminal.o \
	drivers/io.o \
	drivers/frame_buffer.o \
	drivers/pic.o \
	drivers/interrupts.o \
	drivers/interrupt_handlers.o \
	drivers/interrupt_asm.o \
	drivers/hardware_interrupt_enabler.o \
	drivers/keyboard.o

CC = gcc
# -I.            : #include paths start at the repo root ("drivers/...", "source/...")
# -m32           : 32-bit code
# -nostdlib -nostdinc -nostartfiles -nodefaultlibs : no C library, no startup code (we have no OS under us)
# -fno-builtin   : don't replace our code with library calls
# -fno-stack-protector : the stack protector needs library support we don't have
# -fno-pie       : plain absolute addresses (we are linked at a fixed address, 1 MB)
# -Wall -Wextra -Werror : all warnings on, and treat them as errors
CFLAGS = -I. -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie \
	-nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c

LDFLAGS = -T ./source/link.ld -melf_i386

AS = nasm
ASFLAGS = -f elf

all: os.iso

# link every object into the kernel using our linker script
kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

# copy the kernel into the GRUB folder tree and make a bootable CD image
os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R                              \
	            -b boot/grub/stage2_eltorito    \
	            -no-emul-boot                   \
	            -boot-load-size 4               \
	            -A os                           \
	            -input-charset utf8             \
	            -quiet                          \
	            -boot-info-table                \
	            -o os.iso                       \
	            iso

# Task 1: run with no screen, log CPU state to logQ.txt (quit with Ctrl-C, or Ctrl-A then X)
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# Task 3: show the framebuffer in the terminal. Quit from another terminal:
#   telnet localhost 47391   then type   quit
run-curses: os.iso
	qemu-system-i386 -display curses -monitor telnet::47391,server,nowait \
	    -serial mon:stdio -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# pattern rules: how to turn any .c / .asm / .s file into a .o file
%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run run-curses clean
