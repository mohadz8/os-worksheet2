# Worksheet 2 Part 1: Starting a Tiny OS

**Module:** UFCFWK-15-2 Operating Systems
**Author:** Mohamed Seif El Islam Arar

This repo is a tiny operating system that boots a 32-bit x86 machine from scratch with GRUB, sets up its own stack, calls C from assembly and drives the VGA text-mode screen through a 2D framebuffer API. It follows chapters 1 to 4 of *The Little Book about OS Development* and runs in QEMU on csctcloud.

## Repo layout

```
Makefile               build, ISO, run and run-curses targets
.gitignore             keeps build output out of git
source/
  loader.asm           multiboot header, stack setup, calls into C
  link.ld              linker script: load at 1 MB, 4 KB aligned sections
  functions.c/.h       Task 2 C functions
  kmain.c              Task 3 test kernel
drivers/
  io.s, io.h           outb / inb port I/O (assembly)
  frame_buffer.c/.h    framebuffer driver and 2D API
  types.h              fixed-size integer types
iso/boot/grub/
  menu.lst             GRUB config
  stage2_eltorito      GRUB Legacy boot code (from /opt/os)
images/                screenshots
```

## Building and running

```
make               # builds kernel.elf and os.iso
make run           # boots in QEMU with no display, logs CPU state to logQ.txt
make run-curses    # boots in QEMU showing the screen in the terminal
make clean         # removes all build output
```

To quit `run-curses`, open a second terminal and run `telnet localhost 47391`, then type `quit`.

### Fixes to the worksheet code
- `section .text:` has a stray colon, which would make NASM create a section called `.text:` that the linker script's `*(.text)` doesn't match. I used `section .text`.
- The QEMU flag `-d cpu -D logQ.txt` is split over two lines in the PDF (`-d cpu -` / `D logQ.txt`). It is one command.
- The curses command in the PDF has broken spacing (`qe mu-syste m`, `te lne t`), so I typed it again by hand.
- The worksheet's monitor port 45454 was already taken on the shared csctcloud server (`Address already in use`), so `run-curses` uses port 47391. Every student on the same server needs their own port.
- On a modern gcc I added `-fno-pie` so the C code uses plain absolute addresses, which matches a kernel linked at a fixed address.

---

## Task 1: Booting and writing 0xCAFEBABE to EAX

### What it does
The smallest possible OS: GRUB loads the kernel and jumps to it, and the kernel writes `0xCAFEBABE` into `eax` and loops forever.

### Key code

```nasm
MAGIC_NUMBER equ 0x1BADB002     ; multiboot magic number
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum = 0

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
```

```
ENTRY(loader)
SECTIONS {
    . = 0x00100000;            /* load at 1 MB */
    .text ALIGN (0x1000) : { *(.text) }
    ...
```

### How it works
When the machine starts, the BIOS runs its power-on self test, finds the bootable CD image and starts GRUB. GRUB reads `menu.lst`, loads `kernel.elf` and searches its start for the multiboot header. The header is three 32-bit words: the magic number `0x1BADB002`, the flags and a checksum chosen so all three add up to 0. Only if that check passes does GRUB jump to our entry point `loader`.

The linker script places the kernel at 1 MB (`0x00100000`), because the memory below that is used by the BIOS, GRUB and memory-mapped hardware such as the screen at `0xB8000`. Each section is aligned to 4 KB. `loader.o` is linked first so the multiboot header sits at the start of `.text`, where GRUB looks for it.

The Makefile links the kernel with `ld -T source/link.ld -melf_i386`, copies it to `iso/boot/`, and builds `os.iso` with `genisoimage`, using GRUB's `stage2_eltorito` as the CD's boot code.

![EAX = cafebabe](images/ws2_task1_cafebabe.png)
*Screenshot: `make run`, stopped after a few seconds, and `grep EAX=cafebabe logQ.txt` showing the register value.*

### Testing

| Test case | Expected result | Actual result |
|---|---|---|
| `make` from a clean repo | `kernel.elf` and `os.iso` created, no errors | As expected |
| `make run`, then grep log | Line containing `EAX=cafebabe` | `EAX=cafebabe EBX=00009500 ...` |
| `make` again with no changes | `Nothing to be done for 'all'` | As expected |
| `make clean` | All build output removed | As expected |

---

## Task 2: Calling C from assembly

### What it does
The loader sets up a 4 KB stack and calls three C functions: `sum_of_three` from the book, plus my own `max_of_three` and `factorial`. The results are left in registers so they can be checked in the QEMU log.

### Key code

```nasm
KERNEL_STACK_SIZE equ 4096
section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE
...
    mov esp, kernel_stack + KERNEL_STACK_SIZE   ; stack grows down: start at the top

    push dword 3                ; cdecl: arguments pushed right to left
    push dword 2
    push dword 1
    call sum_of_three           ; result in eax
    add esp, 12                 ; caller removes the 3 arguments
    mov ebx, eax                ; ebx is callee-saved, so C won't overwrite it
```

```c
unsigned int factorial(unsigned int n)
{
    unsigned int result = 1;
    unsigned int i;
    if (n > 12) {               /* 13! does not fit in 32 bits */
        return 0;
    }
    for (i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}
```

### How it works
C needs a stack for return addresses, arguments and local variables, but GRUB gives us none. I reserve 4 KB in `.bss` and set `esp` to the end of it, because the x86 stack grows downwards. Calls follow the cdecl convention: arguments are pushed right to left, `call` pushes the return address, the result comes back in `eax`, and the caller removes the arguments with `add esp`. cdecl says C functions must preserve `ebx`, `esi` and `edi`, so I store the three results there, where they survive the later call to `kmain`.

The C code is compiled with `-nostdlib -nostdinc -fno-builtin -fno-stack-protector` because there is no C library in our kernel. `-Wall -Wextra -Werror` makes every warning a build error.

![Task 2 registers](images/ws2_task2_registers.png)
*Screenshot: the `logQ.txt` lines showing EBX = 6, ESI = 9 and EDI = 0x78 (120).*

### Testing

| Test case | Expected result | Actual result |
|---|---|---|
| `sum_of_three(1, 2, 3)` | EBX = 00000006 | 00000006 |
| `max_of_three(4, 9, 2)` (max in the middle) | ESI = 00000009 | 00000009 |
| `factorial(5)` | EDI = 00000078 (120) | 00000078 |
| `factorial(13)` (overflow case, tested from kmain) | 0 shown on screen | 0 |
| Stack balanced after all calls | ESP = 00102000 (top of stack) | 00102000 |

---

## Task 3: Framebuffer driver and 2D API

### What it does
A driver in `drivers/frame_buffer.c` that writes to the screen and moves the cursor, exposed as a 2D API: move to `(x, y)`, write characters, strings and numbers (decimal and hex), set the colour, clear the screen, plus newline, backspace, line wrapping and scrolling. `source/kmain.c` is a test kernel that uses every function.

### API

```c
void fb_set_color(u8int fg, u8int bg);
void fb_clear(void);
void fb_move(u16int x, u16int y);
void fb_write_char(char c);           /* handles '\n' and '\b' */
void fb_write_string(const char *str);
s32int fb_write(const char *buf, u32int len);
void fb_write_int(s32int num);
void fb_write_hex(u32int num);
void fb_newline(void);
void fb_backspace(void);
```

### Key code

```c
static volatile u8int *fb = (volatile u8int *) 0x000B8000;

void fb_write_cell(u32int i, char c, u8int fg, u8int bg)
{
    fb[i * 2]     = (u8int) c;
    fb[i * 2 + 1] = (u8int) (((bg & 0x0F) << 4) | (fg & 0x0F));
}

void fb_move_cursor(u16int pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);   /* 0x3D4, 14 */
    outb(FB_DATA_PORT, (u8int) ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);    /* 0x3D4, 15 */
    outb(FB_DATA_PORT, (u8int) (pos & 0x00FF));
}
```

```nasm
outb:
    mov al, [esp + 8]   ; data byte
    mov dx, [esp + 4]   ; port
    out dx, al
    ret
```

### How it works
The screen uses **memory-mapped I/O**: the 80 × 25 text screen is an array of 2-byte cells starting at `0xB8000`. Cell `(x, y)` is number `y*80 + x`, and its first byte is the ASCII character while the second is the colour attribute (background in the high 4 bits, foreground in the low 4 bits). The pointer is `volatile` so the compiler never removes writes it thinks are unused, because they are really hardware writes.

The cursor uses **I/O ports** instead. The position is a 16-bit number but the data port only takes 8 bits, so I send command 14 to port `0x3D4` followed by the high byte to `0x3D5`, then command 15 and the low byte. C has no way to emit the `out` instruction, so `outb` is written in assembly and reads its two arguments from the stack (`[esp+4]` and `[esp+8]`).

The driver remembers the current position and colours. `fb_move` checks the bounds and ignores positions off the screen instead of writing outside the framebuffer. `fb_write_char` writes a cell, moves right, wraps at column 80 and scrolls the whole screen up a line when it passes the last row. `fb_write_int` builds the digits with `% 10` and `/ 10`, which gives them backwards, so it stores them and prints them in reverse. Negative numbers are converted to unsigned first so that `-2147483648` works. `fb_write_hex` prints 4 bits at a time.

I also wrote `fb_newline` and `fb_backspace` now, because the keyboard work in part 2 needs them.

### Build and run

```
make run-curses
# quit from another terminal:
telnet localhost 47391
quit
```

![Framebuffer test kernel](images/ws2_task3_framebuffer.png)
*Screenshot: the test kernel in curses mode, with a yellow title, numbers, function results, a 16-colour palette, edge positions, line wrapping, backspace and the cursor after the last line.*

### Testing

| Test case | Expected result | Actual result |
|---|---|---|
| `fb_clear` with blue background | Whole screen blue | As expected |
| `fb_move(27, 0)` + string | Title centred on row 0 | As expected |
| `fb_write_int(0)` | `0` | `0` |
| `fb_write_int(-42)` | `-42` | `-42` |
| `fb_write_int(-2147483648)` (edge) | `-2147483648` | `-2147483648` |
| `fb_write_hex(0xCAFEBABE)` | `0xCAFEBABE` | `0xCAFEBABE` |
| All 16 background and foreground colours | 16 coloured blocks and 16 coloured `Ab` | As expected |
| `fb_move(0, 13)` (left edge) | Text starts in column 0 | As expected |
| Text ending in column 79 (right edge) | Last char in the last column | As expected |
| `fb_move(200, 200)` (off screen, error case) | Ignored, text continues where it was | As expected |
| String starting at column 70 | Wraps onto the next line | As expected |
| `"abcX"` then `'\b'` then `"d"` | `abcd` | `abcd` |
| `'\n'` in a string | Next text starts at column 0 of the next row | As expected |
| `fb_write("fb_write: HelloXXXX", 15)` | Only `fb_write: Hello` | As expected |
| Cursor after last write | Blinking cursor right after the final text | As expected |

---

## Reflection

This worksheet showed me how much an operating system normally does for a program before `main` even runs. With no OS underneath, I had to provide everything: a header GRUB would accept, a linker script that puts the code at the right address, and a stack before any C could run. The cdecl convention from worksheet 1 came back in a much more important way, because here I was the one calling C, so I had to push the arguments, clean them up and know which registers would survive.

The framebuffer showed me the two ways of talking to hardware. Memory-mapped I/O is just writing to an address, but the cursor needs I/O ports and therefore a small assembly function. The bug I had to think hardest about was printing the most negative integer, because negating it overflows a signed int. As a security student I also made `fb_move` reject off-screen positions so the driver can never write outside the framebuffer.

`-Werror` was strict but useful: it forced me to fix every warning instead of ignoring it. With more time I would add automatic header dependencies to the Makefile, because at the moment changing a `.h` file needs a `make clean`.

## Acknowledgements

I worked on this on my own. I used an AI assistant (Claude) as a tutor to explain the concepts and to help me write and debug the code. I have gone through all of the code and can explain how it works.
