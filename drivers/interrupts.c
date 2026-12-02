#include "drivers/interrupts.h"
#include "drivers/pic.h"
#include "drivers/io.h"
#include "drivers/frame_buffer.h"
#include "drivers/keyboard.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD         33          /* IRQ1 after remapping: 0x20 + 1 */
#define KEYBOARD_STATUS_PORT        0x64        /* bit 0 set = a scan code is waiting at 0x60 */

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

/* How many characters have been typed since the last Enter, so Backspace can't
 * delete the line above (or the banner). */
static u32int typed_on_line = 0;

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF; /* offset bits 16..31 */
    idt_descriptors[index].offset_low = (address & 0xFFFF);        /* offset bits 0..15 */

    idt_descriptors[index].segment_selector = 0x08; /* GRUB's code segment: 2nd GDT entry (8 bytes each) */
    idt_descriptors[index].reserved = 0x00;         /* Reserved. */

    /*
       Bit:     | 7 | 6 5 | 4 | 3 2 1 0 |
       Content: | P | DPL | S | Type    |
       P    present (1 = this entry is used)
       DPL  privilege level allowed to call it (0 = kernel)
       S    0 for interrupt gates
       Type 0xE = 32-bit interrupt gate (the CPU clears IF, so no nested interrupts)
       => 1000 1110 = 0x8E
    */
    idt_descriptors[index].type_and_attr = (0x01 << 7) |   /* P */
                                           (0x00 << 5) |   /* DPL = 0 */
                                           0xE;            /* 32-bit interrupt gate */
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

    idt.address = (u32int) &idt_descriptors;
    idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1; /* lidt wants size - 1 */
    load_idt((u32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    /* Unmask keyboard interrupt (IRQ1): clear bit 1 of the master PIC's mask */
    outb(PIC_1_DATA, inb(PIC_1_DATA) & ~(1 << 1));
}

/* Interrupt handlers ********************************************************/

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu, u32int interrupt,
                       __attribute__((unused)) struct stack_state stack)
{
    u8int key;

    switch (interrupt) {
        case INTERRUPTS_KEYBOARD:
            while (inb(KEYBOARD_STATUS_PORT) & 1) {     /* read every waiting scan code */
                key = keyboard_handle_scan_code(keyboard_read_scan_code());
                if (key == '\b') {
                    if (typed_on_line > 0) {            /* nothing typed yet: ignore */
                        typed_on_line--;
                        fb_backspace();                 /* remove the last character */
                    }
                } else if (key == '\n') {
                    typed_on_line = 0;
                    fb_newline();                       /* Enter: start a new line */
                } else if (key == KEY_ESCAPE) {
                    typed_on_line = 0;
                    fb_clear();                         /* Esc: clear the screen */
                } else if (key >= ' ' && key <= '~') {
                    typed_on_line++;
                    fb_write_char((char) key);          /* printable character */
                }                                       /* 0, Tab, arrows: ignored here */
            }
            pic_acknowledge(interrupt);                 /* EOI, or the PIC sends no more IRQs */
            break;

        default:
            break;
    }
}
