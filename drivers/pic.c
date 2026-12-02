#include "drivers/pic.h"
#include "drivers/io.h"

/* The worksheet does not give pic.c, so this follows chapter 6 of the book and the OSDev wiki. */

void pic_remap(s32int offset1, s32int offset2)
{
    /* ICW1: start initialisation; we will send ICW4 too. Both PICs now wait for 3 more bytes. */
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);

    /* ICW2: the new interrupt numbers. By default IRQ 0-7 use 0x08-0x0F, which clash with
     * CPU exceptions (e.g. 0x08 = double fault), so we move them above 31. */
    outb(PIC_1_DATA, (u8int) offset1);
    outb(PIC_2_DATA, (u8int) offset2);

    /* ICW3: how the two PICs are wired: the slave is on the master's IRQ 2. */
    outb(PIC_1_DATA, 0x04);     /* master: bit 2 set = slave on IRQ2 */
    outb(PIC_2_DATA, 0x02);     /* slave: its cascade identity is 2 */

    /* ICW4: use 8086 mode. */
    outb(PIC_1_DATA, PIC_ICW4_8086);
    outb(PIC_2_DATA, PIC_ICW4_8086);

    /* Mask (turn off) every IRQ. We unmask only the ones we have handlers for,
     * otherwise e.g. the timer (IRQ0) would fire into an empty IDT entry and crash. */
    outb(PIC_1_DATA, 0xFF);
    outb(PIC_2_DATA, 0xFF);
}

void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END) {
        return;                 /* not from the PIC: nothing to acknowledge */
    }
    if (interrupt >= PIC_2_OFFSET) {
        outb(PIC_2_COMMAND_PORT, PIC_ACKNOWLEDGE);  /* slave IRQs need the slave told too */
    }
    outb(PIC_1_COMMAND_PORT, PIC_ACKNOWLEDGE);      /* the master always needs the EOI */
}
