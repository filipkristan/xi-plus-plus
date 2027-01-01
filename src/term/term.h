#ifndef TERM_H
#define TERM_H

#include "app.h"

#define TERM_LINES 3000
#define TERM_COLS 400

bool term_running(void);
void term_update(const App *a, int cols, int rows);
void term_keys(App *a);
void term_close(void);
int term_count(void);
const char *term_line(int i, int *len);
int term_column(void);
void screen_feed(const char *s, int n);
void screen_width(int cols);

#endif
