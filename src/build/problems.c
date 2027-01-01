#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "build.h"
#include "util.h"

static int kind_of(const char *text, const char **message) {
    char kind[32];
    const char *colon = strchr(text, ':');
    if (!colon || colon - text >= (int)sizeof kind) return PROBLEM_NONE;
    snprintf(kind, sizeof kind, "%.*s", (int)(colon - text), text);
    *message = colon + 1 + strspn(colon + 1, " ");
    if (strstr(kind, "rror")) return PROBLEM_ERROR;
    return strstr(kind, "arning") ? PROBLEM_WARNING : PROBLEM_NONE;
}

static void place(const App *a, Problem *p, const char *base) {
    char joined[1100];
    size_t n = strlen(a->root);
    if (p->path[0] != '/' && strcmp(base, ".") != 0) {
        snprintf(joined, sizeof joined, "%s/%s", base, p->path);
        snprintf(p->path, sizeof p->path, "%.*s", (int)sizeof p->path - 1, joined);
    }
    path_real(p->path, p->real, sizeof p->real);
    if (!p->real[0] || strncmp(p->real, a->root, n) != 0 || p->real[n] != '/') return;
    snprintf(joined, sizeof joined, "%s", p->real + n + 1);
    snprintf(p->path, sizeof p->path, "%.*s", (int)sizeof p->path - 1, joined);
}

static bool entering(const char *line, char *base, int size) {
    const char *at = strstr(line, ": Entering directory ");
    if (strncmp(line, "make", 4) != 0 || !at) return false;
    at += strlen(": Entering directory ");
    if (*at == '\'' || *at == '`') at++;
    int n = (int)strlen(at);
    if (n && at[n - 1] == '\'') n--;
    snprintf(base, size, "%.*s", n, at);
    return true;
}

static bool cmake(const char *line, FILE *f, Problem *p) {
    int kind = strncmp(line, "CMake Error at ", 15) == 0 ? PROBLEM_ERROR : strncmp(line, "CMake Warning at ", 17) == 0 ? PROBLEM_WARNING : 0;
    const char *at = line + (kind == PROBLEM_ERROR ? 15 : 17), *colon = kind ? strchr(at, ':') : NULL;
    char next[1024];
    while (colon && !isdigit((unsigned char)colon[1])) colon = strchr(colon + 1, ':');
    if (!colon || colon - at >= (int)sizeof p->path) return false;
    snprintf(p->path, sizeof p->path, "%.*s", (int)(colon - at), at);
    p->line = atoi(colon + 1);
    p->col = 1;
    p->kind = kind;
    snprintf(p->text, sizeof p->text, "CMake %s", kind == PROBLEM_ERROR ? "error" : "warning");
    while (fgets(next, sizeof next, f)) {
        char *s = next + strspn(next, " \t");
        s[strcspn(s, "\n")] = '\0';
        if (!s[0]) continue;
        snprintf(p->text, sizeof p->text, "%s", s);
        break;
    }
    return true;
}

static bool parse(const char *line, Problem *p) {
    for (const char *s = line + 1; line[0] && *s; s++) {
        int used = 0;
        if (*s == ':') sscanf(s, ":%d:%d: %n", &p->line, &p->col, &used);
        else if (*s == '(') sscanf(s, "(%d:%d) %n", &p->line, &p->col, &used);
        if (!used) continue;
        const char *message;
        p->kind = kind_of(s + used, &message);
        if (p->kind == PROBLEM_NONE || s - line >= (int)sizeof p->path) return false;
        snprintf(p->path, sizeof p->path, "%.*s", (int)(s - line), line);
        snprintf(p->text, sizeof p->text, "%s", message);
        return true;
    }
    return false;
}

void problems_clear(App *a) {
    a->nproblems = 0;
    a->problem = -1;
}

void problems_load(App *a, const char *log, const char *base) {
    problems_clear(a);
    char line[1024], dir[700];
    snprintf(dir, sizeof dir, "%s", base);
    FILE *f = fopen(log, "r");
    while (f && a->nproblems < PROBLEMS_MAX && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = '\0';
        if (entering(line, dir, sizeof dir)) continue;
        if (!cmake(line, f, &a->problems[a->nproblems]) && !parse(line, &a->problems[a->nproblems])) continue;
        place(a, &a->problems[a->nproblems], dir);
        a->nproblems++;
    }
    if (f) fclose(f);
}

bool problems_add(App *a, const Problem *p) {
    if (a->nproblems >= PROBLEMS_MAX) return false;
    Problem *at = &a->problems[a->nproblems];
    *at = *p;
    place(a, at, ".");
    for (int i = 0; i < a->nproblems; i++) {
        Problem *old = &a->problems[i];
        if (old->line != at->line || strcmp(old->real, at->real) != 0) continue;
        if (old->kind == PROBLEM_ERROR || at->kind != PROBLEM_ERROR) return false;
        *old = *at;
        return true;
    }
    a->nproblems++;
    return true;
}

void problems_count(const App *a, int *errors, int *warnings) {
    *errors = *warnings = 0;
    for (int i = 0; i < a->nproblems; i++) ++*(a->problems[i].kind == PROBLEM_ERROR ? errors : warnings);
}

void problems_goto(App *a, int i) {
    if (i < 0 || i >= a->nproblems) return;
    const Problem *p = &a->problems[i];
    if (!docs_open(a, p->path)) return;
    Editor *e = app_doc(a);
    a->problem = i;
    a->show_panel = true;
    a->panel = PANEL_ERRORS;
    e->selecting = false;
    e->cy = clamp(p->line - 1, 0, e->nlines - 1);
    e->cx = e->want_cx = clamp(p->col - 1, 0, e->lines[e->cy].len);
    app_say(a, "%s", p->text);
}

void problems_step(App *a, int dir) {
    int n = a->nproblems;
    if (!n) {
        app_say(a, "No build problems");
        return;
    }
    int from = a->problem < 0 && dir < 0 ? 0 : a->problem;
    problems_goto(a, (from + dir + n) % n);
}

int problems_at(const App *a, const char *real, int line) {
    int kind = PROBLEM_NONE;
    for (int i = 0; i < a->nproblems; i++) {
        const Problem *p = &a->problems[i];
        if (p->kind <= kind || (line >= 0 && p->line != line + 1)) continue;
        if (real[0] && strcmp(p->real, real) == 0) kind = p->kind;
    }
    return kind;
}
