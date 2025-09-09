#define _XOPEN_SOURCE 700
#include "input.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

static struct termios orig_termios;
static int raw_enabled = 0;

static void die(const char *msg) {
    perror(msg);
}

bool input_enable_raw_mode(void) {
    if (raw_enabled) return true;
    if (!isatty(STDIN_FILENO)) return false;
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) return false;

    struct termios raw = orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1; /* 100ms */

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) return false;
    raw_enabled = 1;
    return true;
}

void input_disable_raw_mode(void) {
    if (!raw_enabled) return;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    raw_enabled = 0;
}

static key_event_t arrow_key(int code) {
    key_event_t e = {0};
    e.code = code;
    e.ch = 0;
    return e;
}

key_event_t input_read_key(void) {
    key_event_t e = {0};
    unsigned char c;
    int nread = read(STDIN_FILENO, &c, 1);
    if (nread <= 0) {
        e.code = KEY_NONE;
        return e;
    }

    if (c == '\x1b') { /* ESC or escape seq */
        unsigned char seq[2];
        if (read(STDIN_FILENO, &seq[0], 1) == 0) {
            e.code = KEY_ESC;
            return e;
        }
        if (read(STDIN_FILENO, &seq[1], 1) == 0) {
            e.code = KEY_ESC;
            return e;
        }
        if (seq[0] == '[') {
            switch (seq[1]) {
            case 'A': return arrow_key(KEY_UP);
            case 'B': return arrow_key(KEY_DOWN);
            case 'C': return arrow_key(KEY_RIGHT);
            case 'D': return arrow_key(KEY_LEFT);
            default: break;
            }
        }
        e.code = KEY_ESC;
        return e;
    }

    if (c == '\r' || c == '\n') {
        e.code = KEY_ENTER;
        return e;
    }
    if (c == ' ') {
        e.code = KEY_SPACE;
        return e;
    }

    e.code = KEY_CHAR;
    e.ch = (char)c;
    return e;
}

void input_flush(void) {
    /* consume pending input */
    fd_set set;
    struct timeval tv = {0, 0};
    while (1) {
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        int rv = select(STDIN_FILENO + 1, &set, NULL, NULL, &tv);
        if (rv <= 0) break;
        char buf[64];
        if (read(STDIN_FILENO, buf, sizeof(buf)) <= 0) break;
    }
}

