; loader.asm - Task 1: the smallest possible OS. GRUB jumps to "loader".

global loader                           ; the entry symbol for ELF (named in link.ld)

MAGIC_NUMBER equ 0x1BADB002             ; multiboot magic number GRUB looks for
FLAGS        equ 0x0                    ; multiboot flags
CHECKSUM     equ -MAGIC_NUMBER          ; magic + flags + checksum must equal 0

section .text                           ; code section (the worksheet's "section .text:" has a stray colon)
align 4                                 ; the multiboot header must be 4-byte aligned
    dd MAGIC_NUMBER                     ; write the magic number into the machine code,
    dd FLAGS                            ; the flags,
    dd CHECKSUM                         ; and the checksum

loader:                                 ; entry point (ENTRY(loader) in link.ld)
    mov eax, 0xCAFEBABE                 ; place the number 0xCAFEBABE in eax
.loop:
    jmp .loop                           ; loop forever
