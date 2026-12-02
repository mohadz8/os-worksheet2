#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H

#include "drivers/types.h"      /* worksheet says "drivers/type.h": the file is types.h */

#define KEYBOARD_MAX_ASCII 83   /* highest scan code in our table (0x53, numpad '.') */

/* Special keys are stored in the input buffer as values above 127, so they can't be
 * confused with normal ASCII characters. */
#define KEY_ESCAPE 27           /* ASCII ESC */
#define KEY_UP     0x80         /* arrow up   (scan codes E0 48) */
#define KEY_DOWN   0x81         /* arrow down (scan codes E0 50) */

#define INPUT_BUFFER_SIZE 256   /* circular buffer: holds up to 255 keys */

/* ---- scan codes (Part 1) ---- */

/* Read one scan code from the keyboard's data port 0x60. */
u8int keyboard_read_scan_code(void);

/* Worksheet table: scan code -> lower-case ASCII. 0 if there is no character. */
u8int keyboard_scan_code_to_ascii(u8int scan_code);

/* Full decoding: tracks Shift / Caps Lock and E0 (extended) prefixes, ignores key releases.
 * Returns the key (ASCII or KEY_UP / KEY_DOWN), or 0 if this scan code produces no key. */
u8int keyboard_handle_scan_code(u8int scan_code);

/* ---- input buffer API (Part 2) ---- */

/* Add a key to the buffer. Called by the interrupt handler. Returns 1 if stored, 0 if the
 * buffer was full and the key was dropped. */
u32int keyboard_buffer_put(u8int key);

/* Remove and return the oldest key in the buffer, or 0 if the buffer is empty. Never waits. */
u8int getc(void);

/* Wait for a line of input and store it in buf (at most size-1 characters + '\0').
 * Echoes typed characters, handles backspace, returns on Enter. Returns the line length. */
u32int readline(char *buf, u32int size);

/* Test the circular buffer (empty, order, full, wrap-around) before interrupts are enabled.
 * Returns 1 if every check passed. */
u32int keyboard_buffer_self_test(void);

#endif /* INCLUDE_KEYBOARD_H */
