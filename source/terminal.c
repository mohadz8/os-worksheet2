#include "source/terminal.h"
#include "source/kstring.h"
#include "source/fb_test.h"
#include "drivers/frame_buffer.h"
#include "drivers/keyboard.h"
#include "drivers/io.h"
#include "drivers/hardware_interrupt_enabler.h"

#define LINE_SIZE     128       /* longest command line: 127 characters + '\0' */
#define HISTORY_SIZE  10        /* how many old commands the up arrow can recall */
#define OS_VERSION    "MyOS 1.0 (UFCFWK-15-2 Tiny OS, December 2026)"

/* Colours of the terminal */
#define PROMPT_FG   FB_LIGHT_GREEN
#define ERROR_FG    FB_LIGHT_RED
#define INFO_FG     FB_YELLOW
#define TEXT_BG     FB_BLACK

static u8int text_fg = FB_LIGHT_GREY;           /* normal text colour, changed by "color" */

/* ---- the command table ---- */

/* A command: its name, the function that runs it, and a one-line description for "help".
 * (The worksheet suggests name + function; I added the description.) */
struct command {
    const char *name;
    void (*function)(char *args);               /* pointer to a function taking the arguments */
    const char *description;
};

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_history(char *args);
static void cmd_ls(char *args);
static void cmd_color(char *args);
static void cmd_fbtest(char *args);
static void cmd_shutdown(char *args);

static const struct command commands[] = {
    { "help",     cmd_help,     "list the commands" },
    { "echo",     cmd_echo,     "echo [text] - print the text" },
    { "clear",    cmd_clear,    "clear the screen" },
    { "version",  cmd_version,  "show the OS version" },
    { "history",  cmd_history,  "show recent commands (use Up/Down to recall them)" },
    { "ls",       cmd_ls,       "list files (pretend file system)" },
    { "color",    cmd_color,    "color [name] - change the text colour" },
    { "fbtest",   cmd_fbtest,   "show the worksheet 2 part 1 framebuffer test" },
    { "shutdown", cmd_shutdown, "turn the machine off" },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

/* ---- command history (extension) ---- */
static char history[HISTORY_SIZE][LINE_SIZE];
static u32int history_total = 0;                /* how many commands were ever entered */

static void history_add(const char *line)
{
    kstrcpy(history[history_total % HISTORY_SIZE], line, LINE_SIZE);   /* overwrite the oldest */
    history_total++;
}

/* ---- small output helpers ---- */

static void print_colour(const char *text, u8int fg)
{
    fb_set_color(fg, TEXT_BG);
    fb_write_string(text);
    fb_set_color(text_fg, TEXT_BG);
}

static void print_prompt(void)
{
    print_colour("myos> ", PROMPT_FG);
}

/* ---- line editor with history and tab completion (extensions) ----
 * Same idea as readline() in keyboard.c (which is the plain part 2 API), plus Up/Down/Tab. */

/* Remove what is on the line now and show new_text instead. */
static void replace_line(char *buf, u32int *len, const char *new_text)
{
    while (*len > 0) {                          /* rub out the old text on screen */
        fb_backspace();
        (*len)--;
    }
    kstrcpy(buf, new_text, LINE_SIZE);
    *len = kstrlen(buf);
    fb_write_string(buf);
}

static void tab_complete(char *buf, u32int *len)
{
    u32int i;
    u32int matches = 0;
    const char *match = 0;

    for (i = 0; i < *len; i++) {
        if (buf[i] == ' ') {
            return;                             /* only the command word is completed */
        }
    }
    for (i = 0; i < COMMAND_COUNT; i++) {
        if (kstarts_with(commands[i].name, buf)) {
            matches++;
            match = commands[i].name;
        }
    }
    if (matches == 1) {                         /* one match: finish the word for the user */
        replace_line(buf, len, match);
        if (*len < LINE_SIZE - 1) {
            buf[(*len)++] = ' ';
            buf[*len] = '\0';
            fb_write_char(' ');
        }
    } else if (matches > 1) {                   /* several: list them, then redraw the line */
        fb_newline();
        for (i = 0; i < COMMAND_COUNT; i++) {
            if (kstarts_with(commands[i].name, buf)) {
                print_colour(commands[i].name, INFO_FG);
                fb_write_string("  ");
            }
        }
        fb_newline();
        print_prompt();
        fb_write_string(buf);
    }
}

static void terminal_readline(char *buf)
{
    u32int len = 0;
    u32int browse = history_total;              /* history_total = "the new line", not history */
    u32int oldest = history_total > HISTORY_SIZE ? history_total - HISTORY_SIZE : 0;
    u8int key;

    buf[0] = '\0';
    while (1) {
        key = getc();
        if (key == 0) {
            continue;                           /* nothing typed yet */
        }
        if (key == '\n') {
            fb_newline();
            break;
        } else if (key == '\b') {
            if (len > 0) {                      /* never delete the prompt */
                buf[--len] = '\0';
                fb_backspace();
            }
        } else if (key == KEY_UP) {
            if (browse > oldest) {
                browse--;
                replace_line(buf, &len, history[browse % HISTORY_SIZE]);
            }
        } else if (key == KEY_DOWN) {
            if (browse < history_total) {
                browse++;
                replace_line(buf, &len, browse == history_total ? "" : history[browse % HISTORY_SIZE]);
            }
        } else if (key == '\t') {
            tab_complete(buf, &len);
        } else if (key >= ' ' && key <= '~' && len < LINE_SIZE - 1) {
            buf[len++] = (char) key;            /* normal printable character */
            buf[len] = '\0';
            fb_write_char((char) key);
        }
        /* anything else (Esc, line full, ...) is ignored */
    }
}

/* ---- parsing and running ---- */

static void run_line(char *line)
{
    char *name = line;
    char *args;
    u32int i;

    while (*name == ' ') {                      /* skip leading spaces */
        name++;
    }
    if (*name == '\0') {
        return;                                 /* empty input: just show a new prompt */
    }

    args = name;
    while (*args != ' ' && *args != '\0') {     /* find the end of the command word */
        args++;
    }
    if (*args == ' ') {
        *args = '\0';                           /* end the command name here... */
        args++;
        while (*args == ' ') {                  /* ...and the arguments start after the spaces */
            args++;
        }
    }                                           /* else args points at "" (no arguments) */

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (kstrcmp(name, commands[i].name) == 0) {
            commands[i].function(args);         /* call through the function pointer */
            return;
        }
    }
    print_colour("Unknown command: ", ERROR_FG);
    print_colour(name, ERROR_FG);
    fb_write_string("  (type 'help' for a list)");
    fb_newline();
}

void terminal_run(void)
{
    char line[LINE_SIZE];

    fb_set_color(text_fg, TEXT_BG);
    print_colour("Welcome to MyOS! Type 'help' for the commands.", INFO_FG);
    fb_newline();

    while (1) {
        print_prompt();
        terminal_readline(line);
        if (line[0] != '\0') {
            history_add(line);                  /* save before parsing changes the string */
        }
        run_line(line);
    }
}

/* ---- the commands ---- */

static void cmd_help(char *args)
{
    u32int i;
    (void) args;                                /* not used: stops the unused-parameter error */
    for (i = 0; i < COMMAND_COUNT; i++) {
        print_colour(commands[i].name, INFO_FG);
        fb_move(10, fb_get_y());                /* line the descriptions up in column 10 */
        fb_write_string(commands[i].description);
        fb_newline();
    }
}

static void cmd_echo(char *args)
{
    fb_write_string(args);
    fb_newline();
}

static void cmd_clear(char *args)
{
    (void) args;
    fb_set_color(text_fg, TEXT_BG);
    fb_clear();
}

static void cmd_version(char *args)
{
    (void) args;
    fb_write_string(OS_VERSION);
    fb_newline();
}

static void cmd_history(char *args)
{
    u32int i;
    u32int start = history_total > HISTORY_SIZE ? history_total - HISTORY_SIZE : 0;
    (void) args;
    for (i = start; i < history_total; i++) {
        fb_write_int((s32int) (i + 1));
        fb_write_string("  ");
        fb_write_string(history[i % HISTORY_SIZE]);
        fb_newline();
    }
}

static void cmd_ls(char *args)
{
    (void) args;
    print_colour("boot/", FB_LIGHT_BLUE);
    fb_write_string("   ");
    print_colour("drivers/", FB_LIGHT_BLUE);
    fb_write_string("   kernel.elf   README.md   notes.txt");
    fb_newline();
}

static void cmd_color(char *args)
{
    static const char *names[] = { "white", "grey", "green", "cyan", "yellow", "red" };
    static const u8int values[] = { FB_WHITE, FB_LIGHT_GREY, FB_LIGHT_GREEN,
                                    FB_LIGHT_CYAN, FB_YELLOW, FB_LIGHT_RED };
    u32int i;

    for (i = 0; i < sizeof(values); i++) {
        if (kstrcmp(args, names[i]) == 0) {
            text_fg = values[i];
            fb_set_color(text_fg, TEXT_BG);
            fb_write_string("Text colour changed to ");
            fb_write_string(names[i]);
            fb_newline();
            return;
        }
    }
    print_colour("Usage: color white|grey|green|cyan|yellow|red", ERROR_FG);
    fb_newline();
}

static void cmd_fbtest(char *args)
{
    (void) args;
    fb_test_run();
    while (getc() == 0) {
        /* wait for any key */
    }
    fb_set_color(text_fg, TEXT_BG);
    fb_clear();
}

static void cmd_shutdown(char *args)
{
    (void) args;
    print_colour("Shutting down...", INFO_FG);
    fb_newline();
    disable_hardware_interrupts();              /* no more keyboard interrupts */
    outw(0x604, 0x2000);                        /* QEMU's ACPI power-off port: QEMU exits here */
    /* Only reached on hardware where that port does nothing: */
    print_colour("It is now safe to turn off your computer.", INFO_FG);
    while (1) {
        /* stop here forever, interrupts are off */
    }
}
