# Worksheet 2: Tiny OS

This repo holds both parts of worksheet 2. Part 1 (booting, C from assembly, framebuffer driver) comes first, then Part 2 (interrupts, keyboard, input buffer and terminal) further down. `make run-curses` now boots straight into the Part 2 terminal; the Part 1 framebuffer test is still there as the `fbtest` command.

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

---

# Worksheet 2 Part 2: Inputs and Interrupts

This part adds keyboard input to the Tiny OS through hardware interrupts (chapter 6 of *The Little Book about OS Development*), then builds an input buffer API and a small shell on top of it.

## New files

```
drivers/
  pic.c, pic.h                       PIC remapping, masking and end-of-interrupt
  interrupts.c, interrupts.h         IDT setup and the C interrupt handler
  interrupt_handlers.s               load_idt (lidt)
  interrupt_asm.s                    per-interrupt stubs + common_interrupt_handler (iret)
  hardware_interrupt_enabler.s/.h    sti / cli
  keyboard.c, keyboard.h             scan codes, Shift/Caps/arrows, circular buffer, getc, readline
  io.s, io.h                         now also inb and outw
source/
  terminal.c, terminal.h             the shell
  kstring.c, kstring.h               my own string functions (no C library)
  fb_test.c, fb_test.h               part 1 framebuffer test, now the "fbtest" command
  kmain.c                            sets everything up and starts the terminal
```

### Fixes to the worksheet code
- The headers include `drivers/type.h` / `type.h`, but the file is `types.h`. I include `drivers/types.h` everywhere, because the Makefile uses `-I.`.
- `pic.c` is not given, so I wrote it from chapter 6 of the book: it sends the four initialisation words, then masks every IRQ.
- `outb` and the `fb_*` functions are used but not provided. They come from my part 1 driver (`fb_backspace`, `fb_newline` and `fb_write_char` were written with this in mind).
- `struct cpu_state` lists `eax` first, but `common_interrupt_handler` pushes `eax` first, so `edi` ends up at the lowest address. I reversed the field order so the struct matches the stack.
- `idt.size` must be the size of the table minus 1, which is what `lidt` expects.
- `pic_acknowledge` now also acknowledges the master PIC for IRQs from the slave PIC.
- The Makefile in the PDF uses telnet port `75454`, which can't exist (the maximum is 65535). I used port `47391` instead (see Part 1: `45454` was already taken on the shared server). It also uses the old `-curses` flag instead of `-display curses`, and `clean` deletes `ios/` instead of `iso/`.
- Arrow keys send two bytes, `E0 48` and `E0 50`, and the given table maps `48`/`50` to numpad 8 and 2. My decoder remembers the `E0` prefix, so Up and Down are recognised correctly.

---

## Part 1: Displaying keyboard input

### What it does
Every key press raises an interrupt, and the handler shows the character on screen. Backspace deletes (but never past the start of what was typed), Enter starts a new line, Esc clears the screen, and Shift and Caps Lock give capitals and symbols.

### Key code

```c
void interrupts_install_idt(void)
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);
    idt.address = (u32int) &idt_descriptors;
    idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
    load_idt((u32int) &idt);
    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);
    outb(PIC_1_DATA, inb(PIC_1_DATA) & ~(1 << 1));   /* unmask IRQ1 */
}
```

```nasm
common_interrupt_handler:
    push    eax
    ...
    push    edi
    call    interrupt_handler
    pop     edi
    ...
    pop     eax
    add     esp, 8          ; interrupt number + error code
    iret
```

### How it works
The keyboard is wired to IRQ1 of the PIC. By default the PIC would turn IRQ 0 to 7 into interrupts 8 to 15, which are already used by CPU exceptions (8 is a double fault), so `pic_remap` moves them to 32 to 47. IRQ1 therefore becomes interrupt 33. Every IRQ is masked except the keyboard's. Without the mask, the timer would fire into an empty IDT entry and crash the machine.

The IDT is an array of 256 eight-byte entries. Entry 33 holds the address of `interrupt_handler_33` split into a low and high half, the code segment selector `0x08` and the type `0x8E` (present, kernel privilege, 32-bit interrupt gate). `lidt` tells the CPU where the table is, and `sti` turns interrupts on.

When a key is pressed, the CPU pushes `eflags`, `cs` and `eip` and jumps to `interrupt_handler_33`. The stub pushes a dummy error code and the number 33, so every interrupt reaches `common_interrupt_handler` with the same stack layout. That routine saves the registers and calls the C `interrupt_handler`. The C handler reads scan codes from port `0x60` while bit 0 of port `0x64` says data is waiting, and decodes them. Key releases (bit 7 set) are ignored except for Shift. Finally it sends the end-of-interrupt byte `0x20` to the PIC. Without that EOI the PIC never sends another keyboard interrupt. The assembly then restores the registers and returns with `iret`, which, unlike `ret`, also pops `cs` and `eflags`.

![Keyboard input](images/ws2p2_part1_keyboard.png)
*Screenshot: typed text, capitals with Shift, Enter, and a long line that wraps at 80 columns.*

### Testing

| Test case | Expected result | Actual result |
|---|---|---|
| Type lower-case letters and numbers | Shown as typed | As expected |
| Shift + letter, Shift + 1 | Capital letter, `!` | As expected |
| Caps Lock then a letter | Capital letter | As expected |
| Backspace after typing | Last character removed | As expected |
| Backspace at the start of a new line (edge) | Nothing deleted, line above untouched | As expected |
| Enter | Cursor at the start of the next line | As expected |
| Type past column 79 | Text wraps onto the next line | As expected |
| Esc | Screen cleared, cursor at top left | As expected |
| Key release / unknown key (e.g. F1) | Nothing printed | As expected |

---

## Part 2: Input buffer API

### What it does
The interrupt handler no longer draws anything. It stores each key in a circular buffer. `getc()` takes one key out (or returns 0 if there is none), and `readline(buf, size)` builds a full line from `getc()` with echo, backspace and a size limit.

### Key code

```c
static volatile u8int input_buffer[INPUT_BUFFER_SIZE];
static volatile u32int buffer_head = 0;   /* written only by the interrupt handler */
static volatile u32int buffer_tail = 0;   /* written only by getc */

u32int keyboard_buffer_put(u8int key)
{
    u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;
    if (next == buffer_tail) {
        return 0;                         /* full: drop the key */
    }
    input_buffer[buffer_head] = key;
    buffer_head = next;
    return 1;
}

u8int getc(void)
{
    u8int key;
    if (buffer_head == buffer_tail) {
        return 0;                         /* empty */
    }
    key = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    return key;
}
```

### How it works
The buffer is a 256-byte array used as a ring: `head` is where the next key goes and `tail` is where the next key is read from, and both wrap round with `% INPUT_BUFFER_SIZE`. It is empty when `head == tail` and full when advancing `head` would make it equal `tail`. That leaves one slot unused, but it means I can tell full from empty without a separate counter. When the buffer is full, new keys are dropped instead of overwriting keys that haven't been read yet.

The tricky part is that the interrupt can happen in the middle of `getc`. I avoided a race by giving each variable a single writer: only the interrupt handler changes `head` and only `getc` changes `tail`. `head` is only moved after the key has been stored, so `getc` can never see a slot that is not filled yet. Both variables are `volatile`, so the compiler re-reads them from memory each time instead of keeping an old copy in a register. Another option would be to turn interrupts off with `cli` while `getc` runs.

`readline` keeps calling `getc` until it gets a key. It echoes printable characters, handles Backspace (never past the start of the line), stops storing at `size - 1` characters so there is always room for the `'\0'`, and returns the length when Enter is pressed.

At boot, `keyboard_buffer_self_test()` checks the empty, first-in-first-out, full and wrap-around cases. It runs before `sti`, so a real key press can't change the buffer during the test. `kmain` then asks for a name with `readline(name, 21)`, so the size limit can be seen.

![readline](images/ws2p2_part2_readline.png)
*Screenshot: `Input buffer self-test: PASS`, then a name longer than 20 characters cut to 20.*

### Testing

| Test case | Expected result | Actual result |
|---|---|---|
| `getc()` on an empty buffer (self-test) | Returns 0 | PASS |
| Keys come out in the order they went in (self-test) | `a` then `b` | PASS |
| Put 300 keys into the buffer (buffer full, self-test) | Only 255 stored, rest dropped | PASS |
| Read 255 keys after wrapping round (self-test) | All in the right order, then empty | PASS |
| `readline` with more than 20 characters (limit) | Only 20 kept and shown | As expected |
| `readline` with just Enter (empty input) | Empty string, `Hello, !` | As expected |
| Backspace at the start of `readline` | Nothing deleted | As expected |
| Backspace in the middle of typing | Character removed from screen and buffer | As expected |

---

## Part 3: Terminal

### What it does
A small shell with a green `myos> ` prompt. It reads a line, splits it into a command and its arguments, looks the command up in a table and runs it. Commands: `help`, `echo`, `clear`, `version`, `history`, `ls`, `color`, `fbtest` and `shutdown`. Extensions: command history with the Up and Down arrows, Tab completion, colour, and a pretend `ls`.

### Key code

```c
struct command {
    const char *name;
    void (*function)(char *args);
    const char *description;
};

static const struct command commands[] = {
    { "help",     cmd_help,     "list the commands" },
    { "echo",     cmd_echo,     "echo [text] - print the text" },
    ...
};
```

```c
    args = name;
    while (*args != ' ' && *args != '\0') {
        args++;
    }
    if (*args == ' ') {
        *args = '\0';          /* end the command name */
        args++;
        while (*args == ' ') {
            args++;
        }
    }
    for (i = 0; i < COMMAND_COUNT; i++) {
        if (kstrcmp(name, commands[i].name) == 0) {
            commands[i].function(args);    /* call through the function pointer */
            return;
        }
    }
```

### How it works
`terminal_run` loops forever: print the prompt, read a line, save it in the history, run it. To run a line, `run_line` skips leading spaces and returns straight away if nothing is left, so empty input just shows a new prompt. It then walks to the first space and writes a `'\0'` there. That splits the one string into two in place: `name` points at the command word and `args` at the text after the spaces. The command table is an array of structs holding the name, a function pointer and a description. I search it with my own `kstrcmp`, since there is no C library, and call the matching function through its pointer. Every command function has the same signature `void f(char *args)` so they fit in one table. The ones that ignore their arguments use `(void) args;`, because `-Werror` would otherwise fail the build on an unused parameter. An unknown command prints a red error that suggests `help`.

For the extensions I wrote a line editor on top of `getc`. The arrow keys arrive as the two bytes `E0 48` and `E0 50`, which the keyboard driver turns into the special key values `KEY_UP` and `KEY_DOWN`. The last 10 commands are kept in a ring (`history[total % 10]`). Up and Down move through it, and the current line is rubbed out with backspaces and replaced. Tab looks for commands that start with what has been typed: with one match it completes the word, and with several it lists them and redraws the line. `color` changes the text colour, and `shutdown` writes `0x2000` to port `0x604`, QEMU's power-off port, so QEMU exits.

![Commands](images/ws2p2_part3_commands.png)
*Screenshot: `help`, `echo`, an unknown command, `version`, `ls`, `color cyan` and `echo` keeping spaces inside the arguments.*

![History and tab](images/ws2p2_part3_history_tab.png)
*Screenshot: `echo one` recalled with Up, Up, Enter; the `history` list (a ring of the last 10); `ech` + Tab completed to `echo`; `h` + Tab listing `help  history`.*

![Errors](images/ws2p2_part3_errors.png)
*Screenshot: `color purple` and `color` with no argument showing the usage message, and `   version` with leading spaces still working.*

### Testing

| Test case | Input | Expected result | Actual result |
|---|---|---|---|
| help | `help` | List of 9 commands | As expected |
| echo with text | `echo Hello World!` | `Hello World!` | As expected |
| echo, several spaces | `echo   spaced   args` | `spaced   args` | As expected |
| echo, no text (edge) | `echo` | Empty line | As expected |
| Unknown command (error) | `foo bar` | `Unknown command: foo` in red | As expected |
| Empty input (edge) | Enter | New prompt, nothing else | As expected |
| Only spaces (edge) | `   ` + Enter | New prompt | As expected |
| Leading spaces | `   version` | Version shown | As expected |
| Backspace at the prompt (edge) | Backspace straight away | Prompt not deleted | As expected |
| Line too long (limit) | `echo` + 140 characters | Input stops at 127 characters | As expected |
| clear | `clear` | Screen cleared, prompt at top | As expected |
| version | `version` | `MyOS 1.0 (...)` | As expected |
| History Up | `echo one`, `echo two`, Up, Up, Enter | Runs `echo one` | As expected |
| History Down past newest | Up then Down | Empty line | As expected |
| Up with no history (edge) | Up at first prompt | Nothing happens | As expected |
| history command | `history` | Numbered list of commands | As expected |
| Tab, one match | `ech` + Tab | `echo ` | As expected |
| Tab, several matches | `h` + Tab | Lists `help  history` | As expected |
| Tab, no match | `zz` + Tab | Nothing happens | As expected |
| color, valid | `color cyan` | Text turns cyan | As expected |
| color, invalid (error) | `color purple` | Red usage message | As expected |
| ls | `ls` | Coloured file list | As expected |
| fbtest | `fbtest`, any key | Test screen, then back to the terminal | As expected |
| shutdown | `shutdown` | `Shutting down...`, QEMU exits | As expected |

---

## Reflection

This was the hardest part of the worksheet, because a mistake in interrupt code doesn't give an error message, the machine just resets or stops responding. Working through it taught me why each step exists: the PIC has to be remapped because its default numbers clash with CPU exceptions, the other IRQs have to be masked or they fire into an empty IDT, and the end-of-interrupt byte has to be sent or the keyboard stops after one key. I also found that the worksheet's `struct cpu_state` was in the wrong order for the way the registers are pushed, which only becomes clear when you draw out the stack as the registers are pushed.

The circular buffer made me think about concurrency for the first time at this level. The interrupt can happen between any two instructions of `getc`, so I designed the buffer so each index has only one writer, and used `volatile` so the compiler always reads the latest value. Writing a self-test that runs before interrupts are enabled let me prove the full, empty and wrap-around cases, which are hard to trigger by typing.

For the terminal, the function-pointer table made adding commands very easy: each new command is one function and one line in the table. The parser splits the string in place by writing a `'\0'`, which avoided needing extra memory. If I had more time, I would make `getc` wait with `hlt` instead of busy-looping, so the CPU sleeps until the next interrupt, add left and right arrow keys for editing in the middle of a line, and replace the pretend `ls` with a real in-memory file system.

## Acknowledgements

I worked on both parts on my own. I used an AI assistant (Claude) as a tutor to explain the concepts and to help me write and debug the code. I have gone through all of the code and can explain how it works.
