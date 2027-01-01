#include <string.h>
#include "term.h"

static char text[TERM_LINES][TERM_COLS];
static int len[TERM_LINES];
static int first, count = 1, col, width = 80, state, param;

static int last(void) {
    return (first + count - 1) % TERM_LINES;
}

static void newline(void) {
    if (count < TERM_LINES) count++;
    else first = (first + 1) % TERM_LINES;
    len[last()] = 0;
    col = 0;
}

static void put(char c) {
    int at = last();
    if (col >= width) newline(), at = last();
    while (len[at] < col) text[at][len[at]++] = ' ';
    text[at][col++] = c;
    if (col > len[at]) len[at] = col;
}

static void clear(void) {
    first = 0;
    count = 1;
    len[0] = col = 0;
}

static void control(char c) {
    int at = last(), n = param ? param : 1;
    if (c == 'K') len[at] = col < len[at] ? col : len[at];
    if (c == 'C') col = col + n < width ? col + n : width - 1;
    if (c == 'D') col = col > n ? col - n : 0;
    if (c == 'G') col = n - 1 < width ? n - 1 : width - 1;
    if (c == 'J' && param == 2) clear();
}

static void feed(char c) {
    if (state == 1) {
        state = c == '[' ? 2 : c == ']' ? 3 : 0;
        param = 0;
    } else if (state == 2) {
        if (c >= '0' && c <= '9') param = param < 1000 ? param * 10 + c - '0' : param;
        else if (c == ';') param = 0;
        else if (c >= '@' && c <= '~') state = 0, control(c);
    } else if (state == 3) {
        if (c == '\a') state = 0;
        else if (c == '\033') state = 4;
    } else if (state == 4) {
        state = c == '\\' ? 0 : 3;
    } else if (c == '\033') {
        state = 1;
    } else if (c == '\n') {
        newline();
    } else if (c == '\r') {
        col = 0;
    } else if (c == '\b') {
        if (col > 0) col--;
    } else if (c == '\t') {
        do put(' ');
        while (col % 8 && col < width);
    } else if ((unsigned char)c >= ' ' && c != 127) {
        put(c);
    }
}

void screen_feed(const char *s, int n) {
    for (int i = 0; i < n; i++) feed(s[i]);
}

void screen_width(int cols) {
    width = cols;
}

int term_count(void) {
    return count;
}

const char *term_line(int i, int *n) {
    int at = (first + i) % TERM_LINES;
    *n = len[at];
    return text[at];
}

int term_column(void) {
    return col;
}
