#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"
#include "drivers/keyboard.h"
#include "source/terminal.h"

/* Worksheet 2 part 2: set up interrupts and the keyboard, test the input buffer API,
 * then start the terminal. */

#define NAME_SIZE 21    /* readline keeps at most 20 characters + '\0' */

void kmain(void)
{
    char name[NAME_SIZE];

    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_clear();

    /* Part 2 test: run the circular buffer checks while interrupts are still off,
     * so no real key press can change the buffer during the test. */
    fb_write_string("Input buffer self-test: ");
    if (keyboard_buffer_self_test()) {
        fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string("PASS");
    } else {
        fb_set_color(FB_LIGHT_RED, FB_BLACK);
        fb_write_string("FAIL");
    }
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_newline();

    interrupts_install_idt();       /* IDT entry 33 -> keyboard, remap PIC, unmask IRQ1 */
    enable_hardware_interrupts();   /* sti: from now on key presses interrupt the CPU */

    /* Part 2 demo: readline() with a small buffer, so the size limit is easy to test */
    fb_write_string("What is your name? (max 20 characters): ");
    readline(name, NAME_SIZE);
    fb_write_string("Hello, ");
    fb_write_string(name);
    fb_write_string("!");
    fb_newline();
    fb_newline();

    terminal_run();                 /* Part 3: never returns */
}
