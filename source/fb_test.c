#include "drivers/frame_buffer.h"
#include "source/functions.h"
#include "source/fb_test.h"

/* Worksheet 2 part 1, task 3: test screen that exercises every part of the framebuffer API.
 * Moved here from kmain.c in part 2 so the terminal command "fbtest" can still show it. */

static void draw_title(void)
{
    fb_set_color(FB_WHITE, FB_BLUE);
    fb_clear();                                 /* whole screen blue */
    fb_set_color(FB_YELLOW, FB_BLUE);
    fb_move(27, 0);
    fb_write_string("Tiny OS framebuffer test");
}

static void test_numbers(void)
{
    fb_set_color(FB_WHITE, FB_BLUE);
    fb_move(2, 2);
    fb_write_string("Decimal: ");
    fb_write_int(0);
    fb_write_string("  ");
    fb_write_int(12345);
    fb_write_string("  ");
    fb_write_int(-42);
    fb_write_string("  ");
    fb_write_int(-2147483647 - 1);              /* smallest 32-bit int */

    fb_move(2, 3);
    fb_write_string("Hex:     ");
    fb_write_hex(0xCAFEBABE);
    fb_write_string("  ");
    fb_write_hex(255);
}

static void test_functions(void)
{
    fb_set_color(FB_LIGHT_GREEN, FB_BLUE);
    fb_move(2, 5);
    fb_write_string("sum_of_three(1, 2, 3) = ");
    fb_write_int(sum_of_three(1, 2, 3));
    fb_move(2, 6);
    fb_write_string("max_of_three(4, 9, 2) = ");
    fb_write_int(max_of_three(4, 9, 2));
    fb_move(2, 7);
    fb_write_string("factorial(5) = ");
    fb_write_int((s32int) factorial(5));
    fb_write_string("   factorial(13) = ");
    fb_write_int((s32int) factorial(13));
    fb_write_string(" (too big)");
}

static void test_colours(void)
{
    u8int colour;
    fb_set_color(FB_WHITE, FB_BLUE);
    fb_move(2, 9);
    fb_write_string("Colours:");
    fb_move(2, 10);
    for (colour = 0; colour < 16; colour++) {   /* one block per background colour */
        fb_set_color(FB_WHITE, colour);
        fb_write_string("    ");
    }
    fb_move(2, 11);
    for (colour = 0; colour < 16; colour++) {   /* each foreground colour on black */
        fb_set_color(colour, FB_BLACK);
        fb_write_string("Ab  ");
    }
}

static void test_positions(void)
{
    fb_set_color(FB_LIGHT_RED, FB_BLUE);
    fb_move(0, 13);
    fb_write_string("(0,13) left edge");
    fb_move(66, 13);
    fb_write_string("right edge ->|");  /* 14 chars: columns 66..79 */
    fb_move(2, 14);
    fb_write_string("before ");
    fb_move(200, 200);                      /* off screen: must be ignored */
    fb_write_string("and after an off-screen fb_move(200, 200)");
}

static void test_wrap_and_edit(void)
{
    fb_set_color(FB_WHITE, FB_BLUE);
    fb_move(70, 15);
    fb_write_string("wraps to next line");  /* starts near the right edge */
    fb_move(2, 17);
    fb_write_string("Backspace: abcX");
    fb_write_char('\b');                    /* removes the X */
    fb_write_string("d\nNew line via '\\n' starts at column 0");
    fb_write_string("\n");
    fb_write("fb_write: HelloXXXX", 15);   /* length 15: the XXXX must NOT appear */
}

void fb_test_run(void)
{
    draw_title();
    test_numbers();
    test_functions();
    test_colours();
    test_positions();
    test_wrap_and_edit();

    fb_set_color(FB_WHITE, FB_BLUE);
    fb_move(2, 23);
    fb_write_string("All tests drawn. Press any key to return to the terminal: ");
}
