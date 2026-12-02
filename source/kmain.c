#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"

/* Worksheet 2 part 2, part 1: show what is typed on the keyboard. */

void kmain(void)
{
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_clear();
    fb_set_color(FB_YELLOW, FB_BLACK);
    fb_write_string("Keyboard test: type anything. Backspace deletes, Enter = new line, Esc = clear.");
    fb_newline();
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);

    interrupts_install_idt();       /* IDT entry 33 -> keyboard, remap PIC, unmask IRQ1 */
    enable_hardware_interrupts();   /* sti: from now on key presses interrupt the CPU */

    /* kmain returns to loader.asm, which loops forever. Every key press interrupts that
     * loop, runs interrupt_handler, and iret goes back into the loop. */
}
