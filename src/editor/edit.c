#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "lang.h"

static int char_class(char c) {
    return c == ' ' ? 0 : syntax_is_word(c) ? 1 : 2;
}

void edit_word_left(Editor *e) {
    if (e->cx == 0) {
        if (e->cy > 0) e->cx = e->lines[--e->cy].len;
        return;
    }
    const char *s = e->lines[e->cy].s;
    while (e->cx > 0 && s[e->cx - 1] == ' ') e->cx--;
    if (e->cx == 0) return;
    int class = char_class(s[e->cx - 1]);
    while (e->cx > 0 && char_class(s[e->cx - 1]) == class) e->cx--;
}

void edit_word_right(Editor *e) {
    const Line *l = &e->lines[e->cy];
    if (e->cx == l->len) {
        if (e->cy < e->nlines - 1) e->cy++, e->cx = 0;
        return;
    }
    int class = char_class(l->s[e->cx]);
    while (class && e->cx < l->len && char_class(l->s[e->cx]) == class) e->cx++;
    while (e->cx < l->len && l->s[e->cx] == ' ') e->cx++;
}

void edit_delete_word_left(Editor *e) {
    int x = e->cx, y = e->cy;
    edit_word_left(e);
    if (e->cx != x || e->cy != y) buffer_delete_range(e, e->cx, e->cy, x, y);
}

void edit_delete_word_right(Editor *e) {
    int x = e->cx, y = e->cy;
    edit_word_right(e);
    if (e->cx != x || e->cy != y) buffer_delete_range(e, x, y, e->cx, e->cy);
}

static void selected_lines(const Editor *e, int *y0, int *y1) {
    *y0 = *y1 = e->cy;
    if (!selection_active(e)) return;
    int x0, x1;
    selection_range(e, &x0, y0, &x1, y1);
    if (x1 == 0 && *y1 > *y0) --*y1;
}

static int shifted(int cx, int x, int n) {
    if (cx <= x) return cx;
    return cx + n < x ? x : cx + n;
}

static void splice(Editor *e, int x, int y, int n, const char *s) {
    int cx = e->cx, cy = e->cy, len = (int)strlen(s);
    if (n) buffer_delete_range(e, x, y, x + n, y);
    e->cx = x;
    e->cy = y;
    if (len) buffer_type(e, s, len);
    e->cx = cy == y ? shifted(cx, x, len - n) : cx;
    e->cy = cy;
    if (e->ay == y) e->ax = shifted(e->ax, x, len - n);
}

static bool blank(const Line *l) {
    return line_indent(l) == l->len;
}

void edit_indent(Editor *e) {
    int y0, y1;
    selected_lines(e, &y0, &y1);
    for (int y = y0; y <= y1; y++)
        if (!blank(&e->lines[y])) splice(e, 0, y, 0, "    ");
}

void edit_unindent(Editor *e) {
    int y0, y1;
    selected_lines(e, &y0, &y1);
    for (int y = y0; y <= y1; y++) {
        int n = line_indent(&e->lines[y]);
        if (n) splice(e, 0, y, n < TAB_WIDTH ? n : TAB_WIDTH, "");
    }
}

static bool commented(const Line *l) {
    int x = line_indent(l);
    return l->len >= x + 2 && l->s[x] == '/' && l->s[x + 1] == '/';
}

void edit_toggle_comment(Editor *e) {
    int y0, y1, indent = -1;
    bool all = true;
    selected_lines(e, &y0, &y1);
    for (int y = y0; y <= y1; y++) {
        const Line *l = &e->lines[y];
        if (blank(l)) continue;
        if (indent < 0 || line_indent(l) < indent) indent = line_indent(l);
        if (!commented(l)) all = false;
    }
    for (int y = y0; y <= y1; y++) {
        const Line *l = &e->lines[y];
        if (blank(l)) continue;
        int x = line_indent(l);
        if (all) splice(e, x, y, x + 2 < l->len && l->s[x + 2] == ' ' ? 3 : 2, "");
        else splice(e, indent, y, 0, "// ");
    }
}

void edit_duplicate(Editor *e) {
    int y0, y1, cx = e->cx, cy = e->cy;
    selected_lines(e, &y0, &y1);
    char *text = buffer_copy_range(e, 0, y0, e->lines[y1].len, y1);
    e->cy = y1;
    e->cx = e->lines[y1].len;
    buffer_insert_text(e, "\n");
    buffer_insert_text(e, text);
    free(text);
    int n = y1 - y0 + 1;
    e->cx = cx;
    e->cy = cy + n;
    e->ay += n;
}

void edit_move_lines(Editor *e, int dir) {
    int y0, y1, last = e->nlines - 1;
    selected_lines(e, &y0, &y1);
    if (dir < 0 ? y0 == 0 : y1 == last) return;
    buffer_move_lines(e, y0, y1, dir);
    e->cy += dir;
    e->ay += dir;
    if (e->cy > last) e->cy = last, e->cx = e->lines[last].len;
    if (e->ay > last) e->ay = last, e->ax = e->lines[last].len;
}
