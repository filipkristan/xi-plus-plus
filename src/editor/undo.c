#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "util.h"

#define UNDO_LIMIT 500
#define MERGE_SECONDS 1.0

typedef struct {
    char *text;
    int cx, cy;
} Snapshot;

typedef struct {
    Snapshot *items;
    int count, cap;
} Stack;

struct Undo {
    Stack undo, redo;
    char *cached;
    int cached_version;
    bool last_typing;
    int last_line;
    double last_time;
};

static void push(Stack *s, Snapshot snap) {
    if (s->count == UNDO_LIMIT) {
        free(s->items[0].text);
        memmove(s->items, s->items + 1, (s->count - 1) * sizeof(Snapshot));
        s->count--;
    }
    if (s->count == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 32;
        s->items = realloc(s->items, s->cap * sizeof(Snapshot));
    }
    s->items[s->count++] = snap;
}

static void clear(Stack *s) {
    for (int i = 0; i < s->count; i++) free(s->items[i].text);
    s->count = 0;
}

static char *snapshot_text(const Editor *e) {
    int last = e->nlines - 1;
    return buffer_copy_range(e, 0, 0, e->lines[last].len, last);
}

static void cache(Editor *e) {
    free(e->undo->cached);
    e->undo->cached = snapshot_text(e);
    e->undo->cached_version = e->version;
}

void undo_reset(Editor *e) {
    if (!e->undo) e->undo = calloc(1, sizeof *e->undo);
    clear(&e->undo->undo);
    clear(&e->undo->redo);
    e->undo->last_typing = false;
    cache(e);
}

void undo_record(Editor *e, int cx, int cy, bool typing) {
    if (e->version == e->undo->cached_version) return;
    double now = GetTime();
    bool merge = typing && e->undo->last_typing && e->cy == e->undo->last_line && now - e->undo->last_time < MERGE_SECONDS;
    if (!merge || !e->undo->undo.count) {
        push(&e->undo->undo, (Snapshot){e->undo->cached, cx, cy});
        e->undo->cached = NULL;
    }
    clear(&e->undo->redo);
    e->undo->last_typing = typing;
    e->undo->last_line = e->cy;
    e->undo->last_time = now;
    cache(e);
}

void undo_free(Editor *e) {
    if (!e->undo) return;
    clear(&e->undo->undo);
    clear(&e->undo->redo);
    free(e->undo->undo.items);
    free(e->undo->redo.items);
    free(e->undo->cached);
    free(e->undo);
    e->undo = NULL;
}

static void restore(Editor *e, Stack *from, Stack *to) {
    if (!from->count) return;
    Snapshot snap = from->items[--from->count];
    push(to, (Snapshot){snapshot_text(e), e->cx, e->cy});
    buffer_free(e);
    buffer_init(e);
    e->cx = e->cy = 0;
    buffer_insert_text(e, snap.text);
    free(snap.text);
    e->cy = clamp(snap.cy, 0, e->nlines - 1);
    e->cx = clamp(snap.cx, 0, e->lines[e->cy].len);
    selection_clear(e);
    e->undo->last_typing = false;
    cache(e);
}

void undo_undo(Editor *e) {
    restore(e, &e->undo->undo, &e->undo->redo);
}

void undo_redo(Editor *e) {
    restore(e, &e->undo->redo, &e->undo->undo);
}

bool undo_can(const Editor *e, bool redo) {
    return (redo ? e->undo->redo.count : e->undo->undo.count) > 0 || (!redo && e->version != e->undo->cached_version);
}
