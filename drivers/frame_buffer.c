#include "drivers/frame_buffer.h"
#include "drivers/io.h"

/* The framebuffer is memory-mapped I/O: writing to these addresses changes the screen.
 * Each cell is 2 bytes: [ASCII character][attribute = background << 4 | foreground].
 * volatile tells gcc every write really must happen (it is hardware, not normal memory). */
static volatile u8int *fb = (volatile u8int *) 0x000B8000;

/* Cursor I/O ports and commands */
#define FB_COMMAND_PORT       0x3D4  /* tell the VGA which value we are about to send */
#define FB_DATA_PORT          0x3D5  /* send the value itself */
#define FB_HIGH_BYTE_COMMAND  14     /* "next data byte is the high 8 bits of the position" */
#define FB_LOW_BYTE_COMMAND   15     /* "next data byte is the low 8 bits of the position" */

/* Driver state: where the next character goes, and in which colours */
static u16int cursor_x = 0;
static u16int cursor_y = 0;
static u8int  current_fg = FB_LIGHT_GREY;
static u8int  current_bg = FB_BLACK;

void fb_write_cell(u32int i, char c, u8int fg, u8int bg)
{
    fb[i * 2]     = (u8int) c;                              /* byte 1: the character */
    fb[i * 2 + 1] = (u8int) (((bg & 0x0F) << 4) | (fg & 0x0F)); /* byte 2: bg in high nibble, fg in low */
}

void fb_move_cursor(u16int pos)
{
    /* The position (0..1999) is 16 bits but the port takes 8 bits, so send it in two halves. */
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (u8int) ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, (u8int) (pos & 0x00FF));
}

/* Keep the hardware cursor in step with cursor_x / cursor_y. */
static void update_cursor(void)
{
    fb_move_cursor((u16int) (cursor_y * FB_WIDTH + cursor_x));
}

/* Move every row up by one and blank the bottom row. */
static void scroll_up(void)
{
    u32int i;
    for (i = 0; i < (FB_HEIGHT - 1) * FB_WIDTH * 2; i++) {
        fb[i] = fb[i + FB_WIDTH * 2];           /* copy each byte from the row below */
    }
    for (i = 0; i < FB_WIDTH; i++) {
        fb_write_cell((FB_HEIGHT - 1) * FB_WIDTH + i, ' ', current_fg, current_bg);
    }
}

void fb_set_color(u8int fg, u8int bg)
{
    current_fg = fg;
    current_bg = bg;
}

void fb_clear(void)
{
    u32int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i, ' ', current_fg, current_bg);
    }
    fb_move(0, 0);
}

void fb_move(u16int x, u16int y)
{
    if (x >= FB_WIDTH || y >= FB_HEIGHT) {
        return;                                 /* off screen: ignore rather than write outside */
    }
    cursor_x = x;
    cursor_y = y;
    update_cursor();
}

u16int fb_get_x(void)
{
    return cursor_x;
}

u16int fb_get_y(void)
{
    return cursor_y;
}

void fb_newline(void)
{
    cursor_x = 0;
    if (cursor_y < FB_HEIGHT - 1) {
        cursor_y++;
    } else {
        scroll_up();                            /* already on the last row */
    }
    update_cursor();
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;                             /* go to the end of the previous row */
        cursor_x = FB_WIDTH - 1;
    } else {
        return;                                 /* at (0,0): nothing to delete */
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, ' ', current_fg, current_bg);
    update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    if (c == '\b') {
        fb_backspace();
        return;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, c, current_fg, current_bg);
    cursor_x++;
    if (cursor_x >= FB_WIDTH) {                 /* reached the right edge: wrap */
        fb_newline();
    } else {
        update_cursor();
    }
}

void fb_write_string(const char *str)
{
    while (*str != '\0') {                      /* stop at the 0 terminator */
        fb_write_char(*str);
        str++;
    }
}

s32int fb_write(const char *buf, u32int len)
{
    u32int i;
    for (i = 0; i < len; i++) {
        fb_write_char(buf[i]);
    }
    return (s32int) len;
}

void fb_write_int(s32int num)
{
    char digits[10];                            /* a 32-bit number has at most 10 digits */
    u32int value;
    s32int count = 0;

    if (num < 0) {
        fb_write_char('-');
        value = (u32int) (-(num + 1)) + 1;      /* works even for -2147483648 */
    } else {
        value = (u32int) num;
    }
    do {
        digits[count++] = (char) ('0' + value % 10);   /* take the last digit */
        value /= 10;
    } while (value != 0);
    while (count > 0) {                         /* digits were stored backwards */
        fb_write_char(digits[--count]);
    }
}

void fb_write_hex(u32int num)
{
    const char *hex = "0123456789ABCDEF";
    s32int shift;

    fb_write_string("0x");
    for (shift = 28; shift >= 0; shift -= 4) {  /* 8 hex digits, most significant first */
        fb_write_char(hex[(num >> shift) & 0xF]);
    }
}
