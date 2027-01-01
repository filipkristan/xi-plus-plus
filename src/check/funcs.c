#include <stdio.h>
#include <string.h>
#include "check_private.h"

#define NAME_MAX_LEN 48
#define SLOTS (1 << 15)
#define DEFS_MAX 2048

typedef struct {
    char name[NAME_MAX_LEN];
    int refs;
    bool public;
} Slot;

typedef struct {
    char name[NAME_MAX_LEN], path[512];
    int line, col;
    bool local;
} Definition;

static Slot slots[SLOTS];
static Definition defs[DEFS_MAX];
static int nslots, ndefs;
static bool has_main, full;

static Slot *slot(const char *name, int len) {
    if (len >= NAME_MAX_LEN) return NULL;
    unsigned h = 2166136261u;
    for (int i = 0; i < len; i++) h = (h ^ (unsigned char)name[i]) * 16777619u;
    for (unsigned k = 0; k < SLOTS; k++) {
        Slot *at = &slots[(h + k) & (SLOTS - 1)];
        if (!at->name[0]) {
            if (nslots >= SLOTS / 2) {
                full = true;
                return NULL;
            }
            nslots++;
            memcpy(at->name, name, len);
            at->name[len] = '\0';
            return at;
        }
        if ((int)strlen(at->name) == len && memcmp(at->name, name, len) == 0) return at;
    }
    return NULL;
}

void check_funcs_reset(void) {
    memset(slots, 0, sizeof slots);
    nslots = ndefs = 0;
    has_main = full = false;
}

static void define(const char *path, const char *s, int at, int len) {
    if (len == 4 && memcmp(s + at, "main", 4) == 0) has_main = true;
    if (ndefs >= DEFS_MAX || len >= NAME_MAX_LEN) return;
    Definition *d = &defs[ndefs++];
    memcpy(d->name, s + at, len);
    d->name[len] = '\0';
    snprintf(d->path, sizeof d->path, "%s", path);
    d->line = d->col = 1;
    for (int i = 0; i < at; i++) {
        d->line += s[i] == '\n';
        d->col = s[i] == '\n' ? 1 : d->col + 1;
    }
    d->local = check_static(s, 0, at);
}

void check_funcs_scan(const char *path, const char *s, const char *keep, int n, bool header) {
    for (int i = 0, depth = 0; i < n; i++) {
        if (s[i] == '{') depth++;
        if (s[i] == '}' && depth > 0) depth--;
        if (!check_word(keep[i]) || (i > 0 && check_word(keep[i - 1]))) continue;
        int end = i;
        while (end < n && check_word(keep[end])) end++;
        int open = check_next(s, n, end);
        bool code = s[i] != ' ';
        if (code && !depth && open < n && s[open] == '(') {
            int close = check_match(s, n, open), body = check_next(s, n, close + 1);
            if (!header && body < n && s[body] == '{') define(path, s, i, end - i);
            Slot *at = header && !(body < n && s[body] == '{') ? slot(keep + i, end - i) : NULL;
            if (at) at->public = true;
        } else {
            Slot *at = slot(keep + i, end - i);
            if (at) at->refs++;
        }
        i = end - 1;
    }
}

void check_funcs_report(void (*add)(const char *path, int line, int col, const char *text)) {
    char text[200];
    for (int i = 0; i < ndefs && !full; i++) {
        const Definition *d = &defs[i];
        Slot *at = slot(d->name, (int)strlen(d->name));
        if (!at || at->refs || strcmp(d->name, "main") == 0 || (!d->local && (!has_main || at->public))) continue;
        snprintf(text, sizeof text, "Unused function: %s is never called", d->name);
        add(d->path, d->line, d->col, text);
    }
}
