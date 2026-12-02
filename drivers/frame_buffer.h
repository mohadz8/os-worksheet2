#ifndef INCLUDE_FRAME_BUFFER_H
#define INCLUDE_FRAME_BUFFER_H

#include "drivers/types.h"

/* Screen size of the VGA text-mode framebuffer */
#define FB_WIDTH  80
#define FB_HEIGHT 25

/* The 16 VGA text colours (4 bits each) */
#define FB_BLACK         0
#define FB_BLUE          1
#define FB_GREEN         2
#define FB_CYAN          3
#define FB_RED           4
#define FB_MAGENTA       5
#define FB_BROWN         6
#define FB_LIGHT_GREY    7
#define FB_DARK_GREY     8
#define FB_LIGHT_BLUE    9
#define FB_LIGHT_GREEN   10
#define FB_LIGHT_CYAN    11
#define FB_LIGHT_RED     12
#define FB_LIGHT_MAGENTA 13
#define FB_YELLOW        14
#define FB_WHITE         15

/* ---- low level (chapter 4 of the book) ---- */

/* Write character c with colours fg/bg into cell number i (0 .. 80*25-1). */
void fb_write_cell(u32int i, char c, u8int fg, u8int bg);

/* Move the blinking hardware cursor to cell number pos, using I/O ports. */
void fb_move_cursor(u16int pos);

/* ---- 2D API ---- */

/* Set the colours used by every write after this call. */
void fb_set_color(u8int fg, u8int bg);

/* Fill the whole screen with spaces in the current colours and move to (0, 0). */
void fb_clear(void);

/* Move the write position and the cursor to column x, row y (0-based). Ignored if off screen. */
void fb_move(u16int x, u16int y);

/* Current write position. */
u16int fb_get_x(void);
u16int fb_get_y(void);

/* Write one character at the current position and advance. Handles '\n' and '\b'. */
void fb_write_char(char c);

/* Move to the start of the next line (scrolls at the bottom). */
void fb_newline(void);

/* Delete the character before the cursor. Does nothing at (0, 0). */
void fb_backspace(void);

/* Write a 0-terminated string. */
void fb_write_string(const char *str);

/* Write len characters from buf (the book's fb_write). Returns how many were written. */
s32int fb_write(const char *buf, u32int len);

/* Write a signed number in decimal, e.g. -42. */
void fb_write_int(s32int num);

/* Write an unsigned number in hexadecimal, e.g. 0xCAFEBABE. */
void fb_write_hex(u32int num);

#endif /* INCLUDE_FRAME_BUFFER_H */
