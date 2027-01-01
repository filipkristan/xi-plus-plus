#define _XOPEN_SOURCE 700
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "app.h"
#include "project.h"
#include "util.h"

#define ENTRIES_MAX 2000
#define EXPANDED_MAX 128
#define REFRESH_SECONDS 2.0

static char expanded[EXPANDED_MAX][512];
static int nexpanded;
static int cap;
static double last_refresh;

static int find_expanded(const char *path) {
    for (int i = 0; i < nexpanded; i++)
        if (strcmp(expanded[i], path) == 0) return i;
    return -1;
}

static bool is_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static void add(App *a, const char *path, int depth, bool dir) {
    if (a->nentries == cap) {
        cap = cap ? cap * 2 : 64;
        a->entries = realloc(a->entries, cap * sizeof *a->entries);
    }
    Entry *entry = &a->entries[a->nentries++];
    snprintf(entry->path, sizeof entry->path, "%s", path);
    entry->depth = depth;
    entry->dir = dir;
    entry->open = dir && find_expanded(path) >= 0;
}

static int visible(const struct dirent *ent) {
    return ent->d_name[0] != '.';
}

static void scan(App *a, const char *dir, int depth) {
    struct dirent **names;
    int n = scandir(dir[0] ? dir : ".", &names, visible, alphasort);
    if (n < 0) return;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < n; i++) {
            char path[512];
            int len = snprintf(path, sizeof path, "%s%s%s", dir, dir[0] ? "/" : "", names[i]->d_name);
            if (len >= (int)sizeof path || a->nentries >= ENTRIES_MAX) continue;
            bool folder = is_dir(path);
            if (folder != (pass == 0)) continue;
            add(a, path, depth, folder);
            if (a->entries[a->nentries - 1].open) scan(a, path, depth + 1);
        }
    }
    for (int i = 0; i < n; i++) free(names[i]);
    free(names);
}

void files_refresh(App *a) {
    if (!getcwd(a->root, sizeof a->root)) a->root[0] = '\0';
    a->nentries = 0;
    scan(a, "", 0);
    for (int i = 0; i < a->nentries; i++) {
        a->entries[i].name = path_base(a->entries[i].path);
    }
    last_refresh = GetTime();
}

void files_poll(App *a) {
    if (a->show_files && GetTime() - last_refresh > REFRESH_SECONDS) files_refresh(a);
}

void files_expand_parent(App *a, const char *path) {
    char parent[512];
    snprintf(parent, sizeof parent, "%s", path);
    char *slash = strrchr(parent, '/');
    if (!slash || slash == parent) {
        files_refresh(a);
        return;
    }
    *slash = '\0';
    files_expand(a, parent);
}

void files_expand(App *a, const char *path) {
    char part[512];
    int n = snprintf(part, sizeof part, "%s", path);
    while (n > 0 && part[n - 1] == '/') part[--n] = '\0';
    for (int i = 0; i <= n; i++) {
        if (part[i] != '/' && part[i] != '\0') continue;
        char c = part[i];
        part[i] = '\0';
        if (part[0] && find_expanded(part) < 0 && nexpanded < EXPANDED_MAX)
            snprintf(expanded[nexpanded++], sizeof *expanded, "%s", part);
        part[i] = c;
    }
    files_refresh(a);
}

void files_moved(const char *from, const char *to) {
    size_t n = strlen(from);
    for (int i = 0; i < nexpanded; i++) {
        if (strncmp(expanded[i], from, n) != 0 || (expanded[i][n] && expanded[i][n] != '/')) continue;
        char moved[512];
        snprintf(moved, sizeof moved, "%s%s", to, expanded[i] + n);
        snprintf(expanded[i], sizeof *expanded, "%s", moved);
    }
}

void files_partner(const char *path, char *out, int size) {
    const char *dot = strrchr(path, '.'), *slash = strrchr(path, '/');
    out[0] = '\0';
    if (!dot || (slash && dot < slash)) return;
    const char *other = strcmp(dot, ".c") == 0 ? ".h" : strcmp(dot, ".h") == 0 ? ".c" : NULL;
    if (!other) return;
    snprintf(out, size, "%.*s%s", (int)(dot - path), path, other);
    if (access(out, F_OK) != 0) out[0] = '\0';
}

void files_click(App *a, int row) {
    if (row < 0 || row >= a->nentries) return;
    char path[512];
    snprintf(path, sizeof path, "%s", a->entries[row].path);
    if (!a->entries[row].dir) {
        a->selected[0] = '\0';
        if (docs_open(a, path)) a->message[0] = '\0';
        return;
    }
    snprintf(a->selected, sizeof a->selected, "%s", path);
    a->selected_doc = app_doc(a)->id;
    int at = find_expanded(path);
    if (at < 0) {
        files_expand(a, path);
        return;
    }
    memmove(expanded[at], expanded[at + 1], (--nexpanded - at) * sizeof *expanded);
    files_refresh(a);
}

void files_collapse(App *a) {
    nexpanded = 0;
    a->selected[0] = '\0';
    files_refresh(a);
}

int files_find(const App *a, const char *path) {
    for (int i = 0; i < a->nentries; i++)
        if (strcmp(a->entries[i].path, path) == 0) return i;
    return -1;
}

void files_free(App *a) {
    free(a->entries);
    a->entries = NULL;
    a->nentries = cap = 0;
}
