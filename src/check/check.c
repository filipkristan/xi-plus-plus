#define _DEFAULT_SOURCE
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "check_private.h"
#include "build.h"

#define CHECK_FILE_MAX (4 * 1024 * 1024)
#define CHECK_FILES_MAX 4000
#define CHECK_DEPTH 12

const CheckSetting CHECK_SETTINGS[CHECK_KINDS] = {
    {"check-leaks", "Memory leak check", CHECK_LEAKS},
    {"check-uninit", "Uninitialized variable check", CHECK_UNINIT},
    {"check-vars", "Unused variable check", CHECK_UNUSED_VARS},
    {"check-funcs", "Unused function check", CHECK_UNUSED_FUNCS},
    {"check-frees", "Use after free check", CHECK_FREES},
    {"check-nulls", "Missing NULL check", CHECK_NULLS},
    {"check-locals", "Returned local address check", CHECK_LOCALS},
    {"check-strings", "Unsafe string function check", CHECK_STRINGS},
    {"check-assign", "Assignment in condition check", CHECK_ASSIGN},
    {"sanitize", "Sanitizers", CHECK_SANITIZE},
};

static Problem found[PROBLEMS_MAX];
static int nfound, nfiles, flags;

static void add(const char *path, int line, int col, const char *text) {
    if (nfound >= PROBLEMS_MAX) return;
    Problem *p = &found[nfound++];
    snprintf(p->path, sizeof p->path, "%s", path);
    snprintf(p->text, sizeof p->text, "%s", text);
    p->real[0] = '\0';
    p->line = line;
    p->col = col;
    p->kind = PROBLEM_WARNING;
}

static int by_place(const void *x, const void *y) {
    return ((const Finding *)x)->at - ((const Finding *)y)->at;
}

static void report(const char *path, const char *s, Finding *items, int count) {
    qsort(items, count, sizeof *items, by_place);
    int line = 1, col = 1, at = 0;
    for (int i = 0; i < count; i++) {
        for (; at < items[i].at; at++) {
            line += s[at] == '\n';
            col = s[at] == '\n' ? 1 : col + 1;
        }
        add(path, line, col, items[i].text);
    }
}

void check_reset(int which) {
    nfound = nfiles = 0;
    flags = which;
    check_funcs_reset();
}

static bool ends(const char *name, const char *end) {
    size_t n = strlen(name), m = strlen(end);
    return n > m && strcmp(name + n - m, end) == 0;
}

static void macro_words(const char *s, const char *keep, int n, char *out) {
    int len = 0;
    for (int i = 0; i < n; i++) {
        bool in = s[i] == ' ' && keep[i] != ' ' && keep[i] != '\n';
        if (in) out[len++] = keep[i];
        else if (len && out[len - 1] != ' ') out[len++] = ' ';
    }
    out[len] = '\0';
}

static void scan(const char *path, char *s, int n) {
    char *keep = malloc(n + 1), *macros = malloc(n + 1);
    if (!keep || !macros) {
        free(keep);
        free(macros);
        return;
    }
    memcpy(keep, s, n + 1);
    check_strip(s, n, false);
    check_strip(keep, n, true);
    macro_words(s, keep, n, macros);
    Finding items[PROBLEMS_MAX];
    Findings fs = {items, 0, PROBLEMS_MAX, flags, macros};
    if (flags & CHECK_LEAKS) check_bodies(s, n, check_leaks, &fs);
    if (flags & (CHECK_UNINIT | CHECK_UNUSED_VARS)) check_bodies(s, n, check_vars, &fs);
    if (flags & CHECK_FREES) check_bodies(s, n, check_frees, &fs);
    if (flags & CHECK_NULLS) check_bodies(s, n, check_nulls, &fs);
    if (flags & (CHECK_LOCALS | CHECK_STRINGS | CHECK_ASSIGN)) check_bodies(s, n, check_danger, &fs);
    if (flags & CHECK_UNUSED_FUNCS) check_funcs_scan(path, s, keep, n, ends(path, ".h"));
    report(path, s, items, fs.count);
    free(keep);
    free(macros);
}

void check_file(const char *path) {
    if (!flags || (!ends(path, ".c") && !ends(path, ".h"))) return;
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char *s = malloc(CHECK_FILE_MAX + 1);
    int n = s ? (int)fread(s, 1, CHECK_FILE_MAX, f) : 0;
    fclose(f);
    if (s) {
        s[n] = '\0';
        nfiles++;
        scan(path, s, n);
    }
    free(s);
}

void check_finish(void) {
    check_funcs_report(add);
}

static void walk(const char *dir, int depth) {
    DIR *d = depth < CHECK_DEPTH ? opendir(dir) : NULL;
    if (!d) return;
    struct dirent *ent;
    char path[1100];
    while ((ent = readdir(d)) && nfiles < CHECK_FILES_MAX && nfound < PROBLEMS_MAX) {
        if (ent->d_name[0] == '.' || strcmp(ent->d_name, "build") == 0) continue;
        if (strcmp(dir, ".") == 0) snprintf(path, sizeof path, "%s", ent->d_name);
        else snprintf(path, sizeof path, "%s/%s", dir, ent->d_name);
        if (ends(ent->d_name, ".c") || ends(ent->d_name, ".h")) check_file(path);
        else if (ent->d_type == DT_DIR || ent->d_type == DT_UNKNOWN) walk(path, depth + 1);
    }
    closedir(d);
}

void check_dir(const char *dir) {
    walk(dir, 0);
}

int check_count(void) {
    return nfound;
}

int check_files(void) {
    return nfiles;
}

void check_report(App *a) {
    for (int i = 0; i < nfound; i++) problems_add(a, &found[i]);
}
