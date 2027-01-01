#include "vi_private.h"

static void yank(const Editor *e, Pos p, Pos q, bool lines) {
    char *text = buffer_copy_range(e, p.x, p.y, q.x, q.y);
    free(vs.line_text);
    vs.line_text = NULL;
    if (lines) {
        size_t n = strlen(text);
        text = realloc(text, n + 2);
        memcpy(text + n, "\n", 2);
        vs.line_text = text;
    }
    SetClipboardText(text);
    if (!lines) free(text);
}

void vi_to_indent(Editor *e, int y) {
    e->cy = clamp(y, 0, e->nlines - 1);
    e->cx = line_indent(&e->lines[e->cy]);
}

static void delete_lines(Editor *e, int y0, int y1) {
    int last = e->nlines - 1;
    if (y1 < last) buffer_delete_range(e, 0, y0, 0, y1 + 1);
    else if (y0 > 0) buffer_delete_range(e, len(e, y0 - 1), y0 - 1, len(e, y1), y1);
    else buffer_delete_range(e, 0, 0, len(e, y1), y1);
    vi_to_indent(e, y0);
}

static void shift_lines(Editor *e, char dir, int y0, int y1) {
    e->visual = VISUAL_NONE;
    e->selecting = true;
    e->ax = 0;
    e->ay = y0;
    e->cy = y1;
    e->cx = len(e, y1);
    if (dir == '>') edit_indent(e);
    else edit_unindent(e);
    e->selecting = false;
    vi_to_indent(e, y0);
}

void vi_change_case(Editor *e, char how, Pos p, Pos q) {
    for (int y = p.y; y <= q.y; y++) {
        int x0 = y == p.y ? p.x : 0, x1 = y == q.y ? q.x : len(e, y);
        for (int x = x0; x < x1; x++) {
            unsigned char c = (unsigned char)e->lines[y].s[x];
            bool up = how == 'U' || (how == '~' && islower(c));
            e->lines[y].s[x] = (char)(up ? toupper(c) : tolower(c));
        }
    }
    e->dirty = true;
    e->version++;
}

void vi_operate(App *a, char how, Span s) {
    Editor *e = app_doc(a);
    Pos p = s.from, q = s.to;
    if (q.y < p.y || (q.y == p.y && q.x < p.x)) {
        p = s.to;
        q = s.from;
    }
    vi_set_mode(a, VI_NORMAL);
    if (how == '>' || how == '<') {
        shift_lines(e, how, p.y, q.y);
        return;
    }
    if (s.lines) {
        p.x = 0;
        q.x = len(e, q.y);
    } else {
        q.x = clamp(q.x + s.inclusive, 0, len(e, q.y));
    }
    if (how == 'U' || how == 'u' || how == '~') {
        vi_change_case(e, how, p, q);
        move_to(e, p);
        return;
    }
    yank(e, p, q, s.lines);
    if (how == 'y') {
        if (s.lines) e->cy = p.y;
        else move_to(e, p);
    } else if (how == 'd' && s.lines) {
        delete_lines(e, p.y, q.y);
    } else {
        if (s.lines) p.x = line_indent(&e->lines[p.y]);
        buffer_delete_range(e, p.x, p.y, q.x, q.y);
    }
    if (how == 'c') vi_start_insert(a);
}

void vi_paste(App *a, bool after, int n) {
    Editor *e = app_doc(a);
    const char *clip = GetClipboardText();
    if (!clip || !clip[0]) return;
    char *text = malloc(strlen(clip) + 1);
    strcpy(text, clip);
    bool lines = vs.line_text && strcmp(text, vs.line_text) == 0;
    int first = e->cy + (after ? 1 : 0);
    if (lines) {
        if (after) text[strlen(text) - 1] = '\0';
        while (n--) {
            if (after) {
                e->cx = len(e, e->cy);
                buffer_insert_text(e, "\n");
            } else {
                move_to(e, (Pos){0, first});
            }
            buffer_insert_text(e, text);
        }
        vi_to_indent(e, first);
    } else {
        if (after && e->cx < len(e, e->cy)) e->cx++;
        while (n--) buffer_insert_text(e, text);
        if (e->cx > 0) e->cx--;
    }
    free(text);
}

void vi_join(Editor *e, int n) {
    for (int i = n > 2 ? n - 1 : 1; i > 0 && e->cy < e->nlines - 1; i--) {
        int end = len(e, e->cy), y = e->cy;
        buffer_delete_range(e, end, y, line_indent(&e->lines[y + 1]), y + 1);
        if (end > 0 && end < len(e, y) && e->lines[y].s[end] != ')') {
            buffer_type(e, " ", 1);
            e->cx--;
        }
    }
}

void vi_open_line(App *a, bool below) {
    Editor *e = app_doc(a);
    if (below) {
        e->cx = len(e, e->cy);
        pairs_newline(e);
    } else {
        int indent = line_indent(&e->lines[e->cy]);
        e->cx = 0;
        buffer_insert_text(e, "\n");
        e->cy--;
        e->cx = 0;
        while (indent--) buffer_type(e, " ", 1);
    }
    vi_start_insert(a);
}

void vi_replace_chars(Editor *e, char c, int n) {
    if (e->cx + n > len(e, e->cy)) return;
    memset(e->lines[e->cy].s + e->cx, c, n);
    e->cx += n - 1;
    e->dirty = true;
    e->version++;
}

void vi_type(App *a, char c) {
    Editor *e = app_doc(a);
    if (c == '\n') pairs_newline(e);
    else if (c == '\t') buffer_type(e, "    ", TAB_WIDTH - e->cx % TAB_WIDTH);
    else if (c == '\b' && !pairs_backspace(e)) buffer_backspace(e);
    else if (c != '\b') pairs_type(e, c);
}

void vi_repeat(App *a) {
    char keys[RECORD_MAX];
    int n = vs.nlast;
    memcpy(keys, vs.last_change, n);
    vs.replaying = true;
    for (int i = 0; i < n; i++) {
        if (a->vi_mode != VI_INSERT) vi_press(a, keys[i]);
        else if (keys[i] == ESC) vi_leave_insert(a);
        else {
            vi_type(a, keys[i]);
            if (vs.ntyped < RECORD_MAX) vs.typed[vs.ntyped++] = keys[i];
        }
    }
    vs.replaying = false;
}

void vi_close_tab(App *a) {
    if (a->ndocs == 1 && !app_doc(a)->dirty) a->quit = true;
    else docs_close(a, a->active);
}
