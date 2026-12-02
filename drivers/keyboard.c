#include "drivers/keyboard.h"
#include "drivers/io.h"
#include "drivers/frame_buffer.h"

#define KEYBOARD_DATA_PORT 0x60

#define SCAN_EXTENDED     0xE0  /* the next scan code is an "extended" key (arrows etc.) */
#define SCAN_LEFT_SHIFT   0x2A
#define SCAN_RIGHT_SHIFT  0x36
#define SCAN_CAPS_LOCK    0x3A
#define SCAN_ESCAPE       0x01
#define SCAN_TAB          0x0F
#define SCAN_ARROW_UP     0x48  /* only after an E0 prefix; without it, 0x48 is numpad 8 */
#define SCAN_ARROW_DOWN   0x50  /* only after an E0 prefix; without it, 0x50 is numpad 2 */
#define SCAN_RELEASE_BIT  0x80  /* bit 7 set = key released ("break code") */

/* ---- keyboard state, only changed inside the interrupt handler ---- */
static u8int shift_down = 0;
static u8int caps_lock_on = 0;
static u8int extended_next = 0;

/** read_scan_code:
  * Reads a scan code from the keyboard
  *
  * @return The scan code (NOT an ASCII character!)
  */
u8int keyboard_read_scan_code(void)
{
    return inb(KEYBOARD_DATA_PORT);
}

u8int keyboard_scan_code_to_ascii(u8int scan_code)
{
    // Ignore key releases (scan codes with bit 7 set)
    if (scan_code & 0x80) {
        return 0;
    }

    // Scan code to ASCII mapping for standard US QWERTY keyboard
    switch (scan_code) {

        // Numbers row
        case 0x02: return '1';
        case 0x03: return '2';
        case 0x04: return '3';
        case 0x05: return '4';
        case 0x06: return '5';
        case 0x07: return '6';
        case 0x08: return '7';
        case 0x09: return '8';
        case 0x0A: return '9';
        case 0x0B: return '0';
        case 0x0C: return '-';
        case 0x0D: return '=';
        case 0x0E: return '\b';   // Backspace
        case 0x0F: return '\t';   // Tab (added: used for tab completion)

        // Top letter row
        case 0x10: return 'q';
        case 0x11: return 'w';
        case 0x12: return 'e';
        case 0x13: return 'r';
        case 0x14: return 't';
        case 0x15: return 'y';
        case 0x16: return 'u';
        case 0x17: return 'i';
        case 0x18: return 'o';
        case 0x19: return 'p';
        case 0x1A: return '[';
        case 0x1B: return ']';
        case 0x1C: return '\n';   // Enter

        // Middle letter row
        case 0x1E: return 'a';
        case 0x1F: return 's';
        case 0x20: return 'd';
        case 0x21: return 'f';
        case 0x22: return 'g';
        case 0x23: return 'h';
        case 0x24: return 'j';
        case 0x25: return 'k';
        case 0x26: return 'l';
        case 0x27: return ';';
        case 0x28: return '\'';
        case 0x29: return '`';

        // Bottom letter row
        case 0x2B: return '\\';
        case 0x2C: return 'z';
        case 0x2D: return 'x';
        case 0x2E: return 'c';
        case 0x2F: return 'v';
        case 0x30: return 'b';
        case 0x31: return 'n';
        case 0x32: return 'm';
        case 0x33: return ',';
        case 0x34: return '.';
        case 0x35: return '/';
        case 0x39: return ' ';    // Space bar

        // Numpad
        case 0x37: return '*';    // Numpad *
        case 0x47: return '7';
        case 0x48: return '8';
        case 0x49: return '9';
        case 0x4A: return '-';
        case 0x4B: return '4';
        case 0x4C: return '5';
        case 0x4D: return '6';
        case 0x4E: return '+';
        case 0x4F: return '1';
        case 0x50: return '2';
        case 0x51: return '3';
        case 0x52: return '0';
        case 0x53: return '.';

        default: return 0;        // Unknown scan code
    }
}

/* The character Shift gives for a key on a US keyboard (letters handled separately). */
static u8int shifted(u8int c)
{
    switch (c) {
        case '1': return '!';
        case '2': return '@';
        case '3': return '#';
        case '4': return '$';
        case '5': return '%';
        case '6': return '^';
        case '7': return '&';
        case '8': return '*';
        case '9': return '(';
        case '0': return ')';
        case '-': return '_';
        case '=': return '+';
        case '[': return '{';
        case ']': return '}';
        case ';': return ':';
        case '\'': return '"';
        case '`': return '~';
        case '\\': return '|';
        case ',': return '<';
        case '.': return '>';
        case '/': return '?';
        default:  return c;
    }
}

u8int keyboard_handle_scan_code(u8int scan_code)
{
    u8int ascii;

    if (scan_code == SCAN_EXTENDED) {           /* prefix byte: remember it, no key yet */
        extended_next = 1;
        return 0;
    }
    if (extended_next) {                        /* second byte of an extended key */
        extended_next = 0;
        if (scan_code == SCAN_ARROW_UP) {
            return KEY_UP;
        }
        if (scan_code == SCAN_ARROW_DOWN) {
            return KEY_DOWN;
        }
        return 0;                               /* other extended keys/releases: ignore */
    }

    /* Shift is "held": set on press (make code), cleared on release (break code) */
    if (scan_code == SCAN_LEFT_SHIFT || scan_code == SCAN_RIGHT_SHIFT) {
        shift_down = 1;
        return 0;
    }
    if (scan_code == (SCAN_LEFT_SHIFT | SCAN_RELEASE_BIT) ||
        scan_code == (SCAN_RIGHT_SHIFT | SCAN_RELEASE_BIT)) {
        shift_down = 0;
        return 0;
    }
    if (scan_code == SCAN_CAPS_LOCK) {          /* Caps Lock toggles on each press */
        caps_lock_on = !caps_lock_on;
        return 0;
    }
    if (scan_code & SCAN_RELEASE_BIT) {         /* any other key release: no character */
        return 0;
    }
    if (scan_code == SCAN_ESCAPE) {
        return KEY_ESCAPE;
    }
    if (scan_code > KEYBOARD_MAX_ASCII) {       /* F-keys etc. are not in our table */
        return 0;
    }

    ascii = keyboard_scan_code_to_ascii(scan_code);
    if (ascii >= 'a' && ascii <= 'z') {
        if (shift_down != caps_lock_on) {       /* exactly one of them on = upper case */
            ascii = (u8int) (ascii - 'a' + 'A');
        }
    } else if (shift_down) {
        ascii = shifted(ascii);
    }
    return ascii;
}

/* ---- circular input buffer ----
 * head = where the interrupt handler writes next, tail = where getc reads next.
 * Empty when head == tail. Full when moving head forward would make it equal tail,
 * so one slot is always left unused and we never need a separate counter.
 * Only the interrupt handler changes head and only getc changes tail, so the two never
 * write the same variable (no race). volatile makes gcc re-read them from memory every time,
 * because the interrupt handler can change head between two lines of getc/readline. */
static volatile u8int input_buffer[INPUT_BUFFER_SIZE];
static volatile u32int buffer_head = 0;
static volatile u32int buffer_tail = 0;

u32int keyboard_buffer_put(u8int key)
{
    u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;
    if (next == buffer_tail) {
        return 0;                               /* full: drop the key rather than overwrite */
    }
    input_buffer[buffer_head] = key;
    buffer_head = next;                         /* publish the key only after it is stored */
    return 1;
}

u8int getc(void)
{
    u8int key;
    if (buffer_head == buffer_tail) {
        return 0;                               /* empty: 0 means "no key" */
    }
    key = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    return key;
}

u32int readline(char *buf, u32int size)
{
    u32int len = 0;
    u8int key;

    if (buf == 0 || size == 0) {
        return 0;                               /* nowhere to store anything */
    }
    while (1) {
        key = getc();
        if (key == 0) {
            continue;                           /* buffer empty: wait for the next key */
        }
        if (key == '\n') {
            fb_newline();
            break;
        }
        if (key == '\b') {
            if (len > 0) {                      /* can't delete past the start of the line */
                len--;
                fb_backspace();
            }
            continue;
        }
        if (key < ' ' || key > '~') {
            continue;                           /* ignore Tab, Esc, arrows, ... */
        }
        if (len < size - 1) {                   /* keep 1 byte for the '\0' */
            buf[len++] = (char) key;
            fb_write_char((char) key);
        }
        /* else: line full, ignore extra characters */
    }
    buf[len] = '\0';
    return len;
}

u32int keyboard_buffer_self_test(void)
{
    u32int i;
    u32int ok = 1;

    if (getc() != 0) {                          /* 1. empty buffer returns 0 */
        ok = 0;
    }
    keyboard_buffer_put('a');                   /* 2. first in, first out */
    keyboard_buffer_put('b');
    if (getc() != 'a' || getc() != 'b' || getc() != 0) {
        ok = 0;
    }
    for (i = 0; i < 300; i++) {                 /* 3. full: only SIZE - 1 keys fit */
        keyboard_buffer_put((u8int) ('A' + i % 26));
    }
    for (i = 0; i < INPUT_BUFFER_SIZE - 1; i++) {   /* 4. order kept across the wrap-around */
        if (getc() != (u8int) ('A' + i % 26)) {
            ok = 0;
        }
    }
    if (getc() != 0) {                          /* 5. the 45 extra keys were dropped */
        ok = 0;
    }
    return ok;
}
