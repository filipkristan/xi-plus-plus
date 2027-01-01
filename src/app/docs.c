#define _XOPEN_SOURCE 700
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "app.h"

static int next_id = 1;

void path_real(const char *path, char *out, int size) {
    char real[PATH_MAX];
    out[0] = '\0';
    if (path[0] && realpath(path, real)) snprintf(out, size, "%.*s", size - 1, real);
}

static Editor *new_doc(void) {
    Editor *e = calloc(1, sizeof *e);
    e->id = next_id++;
    return e;
}

static void free_doc(Editor *e) {
    undo_free(e);
    buffer_free(e);
    free(e);
}

static bool untouched(const Editor *e) {
    return !e->path[0] && !e->dirty && e->nlines == 1 && e->lines[0].len == 0;
}

static bool add(App *a, Editor *e) {
    if (a->ndocs && untouched(app_doc(a))) {
        free_doc(app_doc(a));
        a->docs[a->active] = e;
        return true;
    }
    if (a->ndocs == DOCS_MAX) {
        app_say(a, "Too many open files, close one first");
        free_doc(e);
        return false;
    }
    a->active = a->ndocs++;
    a->docs[a->active] = e;
    return true;
}

void docs_new(App *a) {
    Editor *e = new_doc();
    buffer_init(e);
    undo_reset(e);
    add(a, e);
}

static bool is_binary(const char *path) {
    char start[4096];
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t n = fread(start, 1, sizeof start, f);
    fclose(f);
    return memchr(start, '\0', n) != NULL;
}

bool docs_open(App *a, const char *path) {
    char real[1024];
    path_real(path, real, sizeof real);
    for (int i = 0; real[0] && i < a->ndocs; i++) {
        if (strcmp(a->docs[i]->real, real) != 0) continue;
        a->active = i;
        return true;
    }
    if (is_binary(path)) {
        app_say(a, "%s is not a text file", path);
        return false;
    }
    Editor *e = new_doc();
    bool found = buffer_load(e, path);
    if (!found && real[0]) {
        app_say(a, "Could not open %s", path);
        free_doc(e);
        return false;
    }
    snprintf(e->path, sizeof e->path, "%s", path);
    snprintf(e->real, sizeof e->real, "%s", real);
    undo_reset(e);
    return add(a, e);
}

bool docs_save(App *a, Editor *e, const char *path) {
    if (!buffer_save(e, path)) {
        app_say(a, "Could not write %s", path);
        return false;
    }
    if (path != e->path) snprintf(e->path, sizeof e->path, "%s", path);
    path_real(e->path, e->real, sizeof e->real);
    app_say(a, "Saved %s", e->path);
    return true;
}

bool docs_save_all(App *a) {
    for (int i = 0; i < a->ndocs; i++) {
        Editor *e = a->docs[i];
        if (e->dirty && e->path[0] && !docs_save(a, e, e->path)) return false;
    }
    return true;
}

void docs_close(App *a, int i) {
    static int asked;
    static double until;
    Editor *e = a->docs[i];
    if (e->dirty && (asked != e->id || GetTime() > until)) {
        asked = e->id;
        until = GetTime() + CONFIRM_SECONDS;
        a->active = i;
        app_say(a, "%s has unsaved changes, close it again to discard them", e->path[0] ? e->path : "untitled");
        return;
    }
    free_doc(e);
    a->ndocs--;
    memmove(a->docs + i, a->docs + i + 1, (a->ndocs - i) * sizeof *a->docs);
    if (a->active > i || a->active == a->ndocs) a->active--;
    a->message[0] = '\0';
    if (!a->ndocs) {
        a->active = 0;
        docs_new(a);
    }
}

void docs_step(App *a, int dir) {
    a->active = (a->active + dir + a->ndocs) % a->ndocs;
}

bool docs_dirty(const App *a) {
    for (int i = 0; i < a->ndocs; i++)
        if (a->docs[i]->dirty) return true;
    return false;
}

void docs_free(App *a) {
    for (int i = 0; i < a->ndocs; i++) free_doc(a->docs[i]);
    a->ndocs = 0;
}
