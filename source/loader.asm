; loader.asm - entry point of the kernel. GRUB jumps to the label "loader".
; Worksheet 2 Part 1, Tasks 1-3.

global loader                           ; the entry symbol for ELF (named in link.ld)
extern sum_of_three                     ; Task 2: C functions in source/functions.c
extern max_of_three
extern factorial
extern kmain                            ; Task 3: C kernel main in source/kmain.c

MAGIC_NUMBER      equ 0x1BADB002        ; multiboot magic number GRUB looks for
FLAGS             equ 0x0               ; multiboot flags (we need no extra info from GRUB)
CHECKSUM          equ -MAGIC_NUMBER     ; magic + flags + checksum must equal 0
KERNEL_STACK_SIZE equ 4096              ; size of our stack in bytes (4 KB)

section .bss                            ; uninitialised data
align 4                                 ; stack must be 4-byte aligned
kernel_stack:                           ; lowest address of the stack
    resb KERNEL_STACK_SIZE              ; reserve 4 KB for the stack

section .text                           ; code section (worksheet has a stray ':' here, removed)
align 4                                 ; the multiboot header must be 4-byte aligned
    dd MAGIC_NUMBER                     ; multiboot header: magic number,
    dd FLAGS                            ; the flags,
    dd CHECKSUM                         ; and the checksum

loader:
    mov eax, 0xCAFEBABE                 ; Task 1 marker: proves our code ran

    ; ---- Task 2: set up a stack so we can call C ----
    ; The stack grows DOWN, so esp starts at the END (highest address) of the block.
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    ; sum_of_three(1, 2, 3): cdecl pushes arguments right to left
    push dword 3                        ; arg 3
    push dword 2                        ; arg 2
    push dword 1                        ; arg 1
    call sum_of_three                   ; result comes back in eax (6)
    add esp, 12                         ; caller removes the 3 arguments (3 x 4 bytes)
    mov ebx, eax                        ; keep result in ebx (C must not change ebx)

    ; max_of_three(4, 9, 2)
    push dword 2
    push dword 9
    push dword 4
    call max_of_three                   ; eax = 9
    add esp, 12
    mov esi, eax                        ; keep result in esi (callee-saved too)

    ; factorial(5)
    push dword 5
    call factorial                      ; eax = 120 = 0x78
    add esp, 4
    mov edi, eax                        ; keep result in edi (callee-saved too)

    ; ---- Task 3: hand over to the C kernel ----
    call kmain                          ; draws the framebuffer test screen

    mov eax, 0xCAFEBABE                 ; put the marker back so the log ends with it
.loop:
    jmp .loop                           ; nothing else to do: loop forever
