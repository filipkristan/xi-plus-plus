#ifndef VI_PRIVATE_H
#define VI_PRIVATE_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "lang.h"
#include "app.h"
#include "project.h"
#include "find.h"
#include "input.h"
#include "vi.h"
#include "util.h"

#define ESC 27
#define RECORD_MAX 4096

typedef struct {
    int x, y;
} Pos;

typedef struct {
    Pos from, to;
    bool lines, inclusive;
} Span;

typedef struct {
    int count, op_count;
    char op, waiting;
    char seek_kind, seek_char;
    char record[RECORD_MAX], last_change[RECORD_MAX];
    int nrecord, nlast;
    bool recording, replaying;
    char *line_text;
    int insert_x, insert_y;
    int last_doc;
    char typed[RECORD_MAX];
    int ntyped, insert_count;
} ViState;

extern ViState vs;

static inline int len(const Editor *e, int y) {
    return e->lines[y].len;
}

static inline bool visual(const App *a) {
    return a->vi_mode == VI_VISUAL || a->vi_mode == VI_LINES;
}

static inline int class_at(const Editor *e, int x, int y, bool big) {
    if (x >= len(e, y) || e->lines[y].s[x] == ' ') return 0;
    return big || syntax_is_word(e->lines[y].s[x]) ? 1 : 2;
}

static inline void move_to(Editor *e, Pos p) {
    e->cx = p.x;
    e->cy = p.y;
}

void vi_reset_command(App *a);
void vi_set_mode(App *a, int mode);
void vi_start_insert(App *a);
void vi_leave_insert(App *a);
void vi_start_visual(App *a, int mode);
Pos vi_end_word(const Editor *e, Pos p, bool big);
bool vi_seek(const Editor *e, char kind, char c, int n, bool again, Pos *p);
bool vi_motion(App *a, char c, int n, bool counted, Span *span);
bool vi_object(const Editor *e, char c, bool around, Span *s);
void vi_to_indent(Editor *e, int y);
void vi_change_case(Editor *e, char how, Pos p, Pos q);
void vi_operate(App *a, char how, Span s);
void vi_paste(App *a, bool after, int n);
void vi_join(Editor *e, int n);
void vi_open_line(App *a, bool below);
void vi_replace_chars(Editor *e, char c, int n);
void vi_type(App *a, char c);
void vi_repeat(App *a);
void vi_close_tab(App *a);
void vi_press(App *a, char c);

#endif
