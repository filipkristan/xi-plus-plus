#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "app.h"
#include "project.h"

typedef struct {
    char *s;
    size_t len, cap;
} Text;

static Editor *open_doc(const App *a, const char *path) {
    char real[1024];
    path_real(path, real, sizeof real);
    for (int i = 0; real[0] && i < a->ndocs; i++)
        if (strcmp(a->docs[i]->real, real) == 0) return a->docs[i];
    return NULL;
}

static bool fix_doc(Editor *e, LineFix fix, void *ctx) {
    char out[RETEXT_LINE];
    bool dirty = e->dirty, changed = false;
    for (int y = 0; y < e->nlines; y++) {
        if (!fix(e->lines[y].s, e->lines[y].len, out, sizeof out, ctx)) continue;
        buffer_set_line(e, y, out);
        changed = true;
    }
    if (!changed) return false;
    undo_record(e, e->cx, e->cy, false);
    if (!dirty) buffer_save(e, e->path);
    return true;
}

static char *slurp(const char *path, long *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    rewind(f);
    char *text = *len < 0 ? NULL : malloc(*len + 1);
    if (text && fread(text, 1, *len, f) != (size_t)*len) {
        free(text);
        text = NULL;
    }
    fclose(f);
    return text;
}

static void put(Text *t, const char *s, size_t n) {
    if (t->len + n > t->cap) {
        while (t->len + n > t->cap) t->cap = t->cap ? t->cap * 2 : 4096;
        t->s = realloc(t->s, t->cap);
    }
    memcpy(t->s + t->len, s, n);
    t->len += n;
}

static bool fix_file(const char *path, LineFix fix, void *ctx) {
    long len;
    char *text = slurp(path, &len), out[RETEXT_LINE];
    if (!text) return false;
    Text result = {0};
    bool changed = false;
    for (char *start = text, *stop = text + len; start < stop;) {
        char *end = memchr(start, '\n', stop - start);
        if (!end) end = stop;
        int n = (int)(end - start);
        bool cr = n && start[n - 1] == '\r';
        if (fix(start, n - cr, out, sizeof out, ctx)) {
            put(&result, out, strlen(out));
            changed = true;
        } else {
            put(&result, start, n - cr);
        }
        if (cr) put(&result, "\r", 1);
        if (end < stop) put(&result, "\n", 1);
        start = end + 1;
    }
    FILE *f = changed ? fopen(path, "wb") : NULL;
    if (f) {
        changed = fwrite(result.s, 1, result.len, f) == result.len;
        if (fclose(f) != 0) changed = false;
    }
    free(text);
    free(result.s);
    return changed && f;
}

bool retext(App *a, const char *path, LineFix fix, void *ctx) {
    Editor *e = open_doc(a, path);
    return e ? fix_doc(e, fix, ctx) : fix_file(path, fix, ctx);
}
