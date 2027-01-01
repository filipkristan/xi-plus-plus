#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"

static void line_reserve(Line *l, int n) {
    if (n <= l->cap) return;
    while (l->cap < n) l->cap = l->cap ? l->cap * 2 : 16;
    l->s = realloc(l->s, l->cap);
}

static void line_insert(Line *l, int at, const char *s, int n) {
    if (n <= 0) return;
    line_reserve(l, l->len + n);
    memmove(l->s + at + n, l->s + at, l->len - at);
    memcpy(l->s + at, s, n);
    l->len += n;
}

static void line_erase(Line *l, int at, int n) {
    if (n <= 0) return;
    memmove(l->s + at, l->s + at + n, l->len - at - n);
    l->len -= n;
}

static Line *insert_line(Editor *e, int at) {
    if (e->nlines == e->caplines) {
        e->caplines = e->caplines ? e->caplines * 2 : 64;
        e->lines = realloc(e->lines, e->caplines * sizeof(Line));
    }
    memmove(e->lines + at + 1, e->lines + at, (e->nlines - at) * sizeof(Line));
    e->nlines++;
    e->lines[at] = (Line){0};
    return &e->lines[at];
}

static void remove_line(Editor *e, int at) {
    free(e->lines[at].s);
    memmove(e->lines + at, e->lines + at + 1, (e->nlines - at - 1) * sizeof(Line));
    e->nlines--;
}

static void touch(Editor *e) {
    e->dirty = true;
    e->version++;
}

int line_indent(const Line *l) {
    int n = 0;
    while (n < l->len && l->s[n] == ' ') n++;
    return n;
}

void buffer_init(Editor *e) {
    insert_line(e, 0);
}

void buffer_free(Editor *e) {
    for (int i = 0; i < e->nlines; i++) free(e->lines[i].s);
    free(e->lines);
    e->lines = NULL;
    e->nlines = e->caplines = 0;
}

bool buffer_load(Editor *e, const char *path) {
    buffer_init(e);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    Line *l = &e->lines[0];
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\r') continue;
        if (c == '\n') {
            l = insert_line(e, e->nlines);
            continue;
        }
        if (c == '\t') {
            line_insert(l, l->len, "    ", TAB_WIDTH);
            continue;
        }
        char ch = (char)c;
        line_insert(l, l->len, &ch, 1);
    }
    fclose(f);
    return true;
}

bool buffer_save(Editor *e, const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    for (int i = 0; i < e->nlines; i++) {
        if (e->lines[i].len) fwrite(e->lines[i].s, 1, e->lines[i].len, f);
        if (i < e->nlines - 1) fputc('\n', f);
    }
    bool ok = fclose(f) == 0;
    if (ok) e->dirty = false;
    return ok;
}

void buffer_set_line(Editor *e, int y, const char *s) {
    Line *l = &e->lines[y];
    l->len = 0;
    line_insert(l, 0, s, (int)strlen(s));
    if (e->cy == y && e->cx > l->len) e->cx = e->want_cx = l->len;
    touch(e);
}

void buffer_type(Editor *e, const char *s, int n) {
    line_insert(&e->lines[e->cy], e->cx, s, n);
    e->cx += n;
    touch(e);
}

static void split_line(Editor *e, int indent) {
    Line *next = insert_line(e, e->cy + 1);
    Line *cur = &e->lines[e->cy];
    for (int i = 0; i < indent; i++) line_insert(next, next->len, " ", 1);
    line_insert(next, next->len, cur->s + e->cx, cur->len - e->cx);
    cur->len = e->cx;
    e->cy++;
    e->cx = indent;
}

void buffer_newline(Editor *e) {
    int indent = line_indent(&e->lines[e->cy]);
    split_line(e, indent < e->cx ? indent : e->cx);
    touch(e);
}

void buffer_insert_text(Editor *e, const char *s) {
    while (*s) {
        int n = (int)strcspn(s, "\r\n\t");
        if (n) {
            line_insert(&e->lines[e->cy], e->cx, s, n);
            e->cx += n;
            s += n;
            continue;
        }
        if (*s == '\n') split_line(e, 0);
        if (*s == '\t') {
            line_insert(&e->lines[e->cy], e->cx, "    ", TAB_WIDTH);
            e->cx += TAB_WIDTH;
        }
        s++;
    }
    touch(e);
}

void buffer_delete_range(Editor *e, int x0, int y0, int x1, int y1) {
    Line *first = &e->lines[y0];
    if (y0 == y1) {
        line_erase(first, x0, x1 - x0);
    } else {
        Line *last = &e->lines[y1];
        first->len = x0;
        line_insert(first, x0, last->s + x1, last->len - x1);
        for (int y = y1; y > y0; y--) remove_line(e, y);
    }
    e->cx = x0;
    e->cy = y0;
    touch(e);
}

char *buffer_copy_range(const Editor *e, int x0, int y0, int x1, int y1) {
    size_t size = 1;
    for (int y = y0; y <= y1; y++) size += e->lines[y].len + 1;
    char *out = malloc(size), *p = out;
    for (int y = y0; y <= y1; y++) {
        const Line *l = &e->lines[y];
        int a = y == y0 ? x0 : 0, b = y == y1 ? x1 : l->len;
        if (b > a) memcpy(p, l->s + a, b - a), p += b - a;
        if (y < y1) *p++ = '\n';
    }
    *p = '\0';
    return out;
}

void buffer_backspace(Editor *e) {
    Line *cur = &e->lines[e->cy];
    if (e->cx > 0) {
        int n = 1;
        if (line_indent(cur) >= e->cx) n = (e->cx - 1) % TAB_WIDTH + 1;
        line_erase(cur, e->cx - n, n);
        e->cx -= n;
    } else if (e->cy > 0) {
        Line *prev = &e->lines[e->cy - 1];
        e->cx = prev->len;
        line_insert(prev, prev->len, cur->s, cur->len);
        remove_line(e, e->cy);
        e->cy--;
    } else {
        return;
    }
    touch(e);
}

void buffer_delete(Editor *e) {
    Line *cur = &e->lines[e->cy];
    if (e->cx < cur->len) {
        line_erase(cur, e->cx, 1);
    } else if (e->cy < e->nlines - 1) {
        line_insert(cur, e->cx, e->lines[e->cy + 1].s, e->lines[e->cy + 1].len);
        remove_line(e, e->cy + 1);
    } else {
        return;
    }
    touch(e);
}

void buffer_move_lines(Editor *e, int y0, int y1, int dir) {
    int from = dir < 0 ? y0 - 1 : y1 + 1, to = dir < 0 ? y1 : y0;
    Line moved = e->lines[from];
    memmove(e->lines + y0 + dir, e->lines + y0, (y1 - y0 + 1) * sizeof(Line));
    e->lines[to] = moved;
    touch(e);
}
