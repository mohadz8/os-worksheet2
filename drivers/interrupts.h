#ifndef INCLUDE_INTERRUPTS
#define INCLUDE_INTERRUPTS

#include "drivers/types.h"      /* worksheet says "type.h": the file is types.h */

/* What lidt loads: the size (in bytes, minus 1) and address of the IDT */
struct IDT {
    u16int size;
    u32int address;
} __attribute__((packed));      /* packed: no padding bytes, the CPU expects exactly 6 bytes */

/* One 8-byte IDT entry */
struct IDTDescriptor {
    /* The lowest 32 bits */
    u16int offset_low;          /* handler address bits 0..15 */
    u16int segment_selector;    /* code segment selector in the GDT (0x08) */

    /* The highest 32 bits */
    u8int reserved;             /* always 0 */
    u8int type_and_attr;        /* present bit, privilege level, gate type */
    u16int offset_high;         /* handler address bits 16..31 */
} __attribute__((packed));

/* Registers saved by common_interrupt_handler. It pushes eax first and edi last, and the
 * stack grows down, so edi is at the LOWEST address. A struct's first field is at its lowest
 * address, so the fields are listed edi first. (The worksheet lists eax first, which would
 * swap the values. It never reads them, so it didn't matter there.) */
struct cpu_state {
    u32int edi;
    u32int esi;
    u32int ebp;
    u32int edx;
    u32int ecx;
    u32int ebx;
    u32int eax;
} __attribute__((packed));

/* Pushed by the CPU (and our error-code 0) before the handler runs */
struct stack_state {
    u32int error_code;
    u32int eip;
    u32int cs;
    u32int eflags;
} __attribute__((packed));

/* Called from common_interrupt_handler in interrupt_asm.s */
void interrupt_handler(struct cpu_state cpu, u32int interrupt, struct stack_state stack);

/* Fill in the IDT, load it, remap the PIC and unmask the keyboard. */
void interrupts_install_idt(void);

/* Wrappers around ASM. */
void load_idt(u32int idt_address);      /* interrupt_handlers.s */
void interrupt_handler_33(void);        /* interrupt_asm.s: keyboard (IRQ1) */

#endif /* INCLUDE_INTERRUPTS */
