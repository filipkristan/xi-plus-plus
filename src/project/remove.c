#define _XOPEN_SOURCE 700
#include <ftw.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "app.h"
#include "project.h"
#include "input.h"
#include "util.h"

static int counted;

static int count_one(const char *path, const struct stat *st, int flag, struct FTW *ftw) {
    (void)path, (void)st, (void)ftw;
    if (flag == FTW_F || flag == FTW_SL) counted++;
    return 0;
}

static int remove_one(const char *path, const struct stat *st, int flag, struct FTW *ftw) {
    (void)st, (void)flag, (void)ftw;
    return remove(path);
}

static void close_docs(App *a, const char *path) {
    char real[1024];
    path_real(path, real, sizeof real);
    size_t n = strlen(real);
    for (int i = a->ndocs - 1; n && i >= 0; i--) {
        const char *r = a->docs[i]->real;
        if (strncmp(r, real, n) != 0 || (r[n] && r[n] != '/')) continue;
        a->docs[i]->dirty = false;
        docs_close(a, i);
    }
}

static void ask(App *a, const char *path, const char *other, bool dir) {
    counted = 0;
    if (dir) nftw(path, count_one, 16, FTW_PHYS);
    if (dir) app_say(a, "Delete folder %s and the %d file%s in it?", path, counted, plural(counted));
    else if (other[0]) app_say(a, "Delete module %s and %s?", path, other);
    else app_say(a, "Delete %s?", path);
}

static bool target(App *a, const char *path, char *other, int size, bool *dir) {
    struct stat st;
    if (!path[0] || strcmp(path, ".") == 0 || lstat(path, &st) != 0) {
        app_say(a, "Pick a file or folder in the file list to delete");
        return false;
    }
    *dir = S_ISDIR(st.st_mode);
    other[0] = '\0';
    if (!*dir) files_partner(path, other, size);
    return true;
}

void files_delete_ask(App *a, const char *path) {
    char other[600];
    bool dir;
    if (!target(a, path, other, sizeof other, &dir)) return;
    snprintf(a->deleting, sizeof a->deleting, "%s", path);
    prompt_start(a, PROMPT_DELETE);
    ask(a, a->deleting, other, dir);
}

bool files_delete(App *a) {
    char path[512], other[600];
    bool dir;
    snprintf(path, sizeof path, "%s", a->deleting);
    a->deleting[0] = '\0';
    if (!target(a, path, other, sizeof other, &dir)) return false;
    close_docs(a, path);
    if (other[0]) close_docs(a, other);
    bool ok = dir ? nftw(path, remove_one, 16, FTW_DEPTH | FTW_PHYS) == 0 : remove(path) == 0;
    if (ok && other[0]) ok = remove(other) == 0;
    a->selected[0] = '\0';
    files_refresh(a);
    if (ok) app_say(a, "Deleted %s%s%s", path, other[0] ? " and " : "", other);
    else app_say(a, "Could not delete all of %s", path);
    return ok;
}
