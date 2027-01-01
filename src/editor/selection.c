#include <stdlib.h>
#include <string.h>
#include "editor.h"

bool selection_active(const Editor *e) {
    if (e->selecting && e->visual) return true;
    return e->selecting && (e->ax != e->cx || e->ay != e->cy);
}

void selection_range(const Editor *e, int *x0, int *y0, int *x1, int *y1) {
    bool anchor_first = e->ay < e->cy || (e->ay == e->cy && e->ax < e->cx);
    *x0 = anchor_first ? e->ax : e->cx;
    *y0 = anchor_first ? e->ay : e->cy;
    *x1 = anchor_first ? e->cx : e->ax;
    *y1 = anchor_first ? e->cy : e->ay;
    if (e->visual == VISUAL_CHARS && *x1 < e->lines[*y1].len) ++*x1;
    if (e->visual == VISUAL_LINES) *x0 = 0, *x1 = e->lines[*y1].len;
}

void selection_anchor(Editor *e, int x, int y) {
    if (e->selecting) return;
    e->selecting = true;
    e->ax = x;
    e->ay = y;
}

void selection_clear(Editor *e) {
    e->selecting = false;
    e->visual = VISUAL_NONE;
}

bool selection_delete(Editor *e) {
    if (!selection_active(e)) return false;
    int x0, y0, x1, y1;
    selection_range(e, &x0, &y0, &x1, &y1);
    buffer_delete_range(e, x0, y0, x1, y1);
    selection_clear(e);
    return true;
}

void selection_all(Editor *e) {
    e->selecting = true;
    e->ax = 0;
    e->ay = 0;
    e->cy = e->nlines - 1;
    e->cx = e->lines[e->cy].len;
}

static void select_line(Editor *e) {
    e->selecting = true;
    if (e->cy < e->nlines - 1) {
        e->ax = 0;
        e->ay = e->cy;
        e->cx = 0;
        e->cy++;
    } else if (e->cy > 0) {
        e->ay = e->cy - 1;
        e->ax = e->lines[e->ay].len;
        e->cx = e->lines[e->cy].len;
    } else {
        e->ax = e->ay = 0;
        e->cx = e->lines[0].len;
    }
}

static char *line_clip;

static void copy_line(const Editor *e) {
    const Line *l = &e->lines[e->cy];
    free(line_clip);
    line_clip = malloc(l->len + 2);
    if (l->len) memcpy(line_clip, l->s, l->len);
    line_clip[l->len] = '\n';
    line_clip[l->len + 1] = '\0';
    SetClipboardText(line_clip);
}

static void copy_active(const Editor *e) {
    free(line_clip);
    line_clip = NULL;
    int x0, y0, x1, y1;
    selection_range(e, &x0, &y0, &x1, &y1);
    char *text = buffer_copy_range(e, x0, y0, x1, y1);
    SetClipboardText(text);
    free(text);
}

void selection_copy(Editor *e) {
    if (selection_active(e)) copy_active(e);
    else copy_line(e);
}

void selection_cut(Editor *e) {
    if (selection_active(e)) {
        copy_active(e);
        selection_delete(e);
        return;
    }
    copy_line(e);
    select_line(e);
    if (!selection_delete(e)) e->selecting = false;
}

void selection_paste(Editor *e) {
    const char *text = GetClipboardText();
    if (!text || !text[0]) return;
    if (!selection_active(e) && line_clip && strcmp(text, line_clip) == 0) {
        int cx = e->cx;
        e->cx = 0;
        buffer_insert_text(e, text);
        e->cx = cx < e->lines[e->cy].len ? cx : e->lines[e->cy].len;
        return;
    }
    selection_delete(e);
    buffer_insert_text(e, text);
}
