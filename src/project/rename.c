#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "app.h"
#include "project.h"
#include "util.h"

static bool under(const char *path, const char *dir, size_t n) {
    return n && strncmp(path, dir, n) == 0 && (path[n] == '\0' || path[n] == '/');
}

static const char *ext_of(const char *path) {
    const char *dot = strrchr(path_base(path), '.');
    return dot ? dot : "";
}

static void stem(const char *path, char *out, int size) {
    const char *base = path_base(path);
    snprintf(out, size, "%.*s", (int)(strlen(base) - strlen(ext_of(path))), base);
}

static void guard(const char *name, char *out, int size) {
    int n = 0;
    for (; name[n] && n < size - 3; n++)
        out[n] = isalnum((unsigned char)name[n]) ? (char)toupper((unsigned char)name[n]) : '_';
    snprintf(out + n, size - n, "_H");
}

static void move_docs(App *a, const char *old_real, const char *to) {
    size_t n = strlen(old_real);
    for (int i = 0; i < a->ndocs; i++) {
        Editor *e = a->docs[i];
        if (!under(e->real, old_real, n)) continue;
        snprintf(e->path, sizeof e->path, "%s%s", to, e->real + n);
        path_real(e->path, e->real, sizeof e->real);
    }
}

static void move_selected(App *a, const char *from, const char *to) {
    char moved[512];
    size_t n = strlen(from);
    if (!under(a->selected, from, n)) return;
    snprintf(moved, sizeof moved, "%s%s", to, a->selected + n);
    snprintf(a->selected, sizeof a->selected, "%s", moved);
}

static bool move(App *a, const char *from, const char *to) {
    char old_real[1024];
    path_real(from, old_real, sizeof old_real);
    if (rename(from, to) != 0) {
        if (errno == ENOENT) app_say(a, "The folder for %s doesn't exist", to);
        else app_say(a, "Could not rename %s: %s", from, strerror(errno));
        return false;
    }
    move_docs(a, old_real, to);
    move_selected(a, from, to);
    files_moved(from, to);
    return true;
}

typedef struct {
    char from[300], to[300];
} Guard;

static bool fix_guard(const char *line, int len, char *out, int size, void *ctx) {
    const Guard *g = ctx;
    int i = 0, n = (int)strlen(g->from);
    while (i < len && (line[i] == ' ' || line[i] == '\t')) i++;
    for (int k = 0; k < 2; k++) {
        const char *word = k ? "#define " : "#ifndef ";
        if (len - i != 8 + n || memcmp(line + i, word, 8) != 0 || memcmp(line + i + 8, g->from, n) != 0) continue;
        snprintf(out, size, "%.*s%s%s", i, line, word, g->to);
        return true;
    }
    return false;
}

static void rename_guard(App *a, const char *from, const char *to) {
    char old_name[256], new_name[256];
    Guard g;
    if (strcmp(ext_of(from), ".h") != 0 || strcmp(ext_of(to), ".h") != 0) return;
    stem(from, old_name, sizeof old_name);
    stem(to, new_name, sizeof new_name);
    if (strcmp(old_name, new_name) == 0) return;
    guard(old_name, g.from, sizeof g.from);
    guard(new_name, g.to, sizeof g.to);
    retext(a, to, fix_guard, &g);
}

static bool find_partner(App *a, const char *from, const char *dest, char *other, char *other_dest, int size) {
    struct stat st;
    other[0] = other_dest[0] = '\0';
    if (lstat(from, &st) != 0 || !S_ISREG(st.st_mode) || strcmp(ext_of(from), ext_of(dest)) != 0) return true;
    files_partner(from, other, size);
    if (!other[0]) return true;
    snprintf(other_dest, size, "%.*s%s", (int)(strlen(dest) - strlen(ext_of(dest))), dest, ext_of(other));
    if (lstat(other_dest, &st) != 0) return true;
    app_say(a, "%s already exists", other_dest);
    return false;
}

bool files_rename(App *a, const char *from, const char *to) {
    char dest[512], other[600], other_dest[600];
    struct stat st;
    int n = snprintf(dest, sizeof dest, "%s", to);
    while (n > 1 && dest[n - 1] == '/') dest[--n] = '\0';
    if (!dest[0] || dest[0] == '/') {
        app_say(a, "Type a new name, folders are relative to the project");
        return false;
    }
    if (strcmp(dest, from) == 0) return true;
    if (lstat(dest, &st) == 0) {
        app_say(a, "%s already exists", dest);
        return false;
    }
    if (!find_partner(a, from, dest, other, other_dest, sizeof other)) return false;
    if (!move(a, from, dest)) return false;
    if (other[0] && !move(a, other, other_dest)) {
        move(a, dest, from);
        return false;
    }
    Move moves[] = {{from, dest}, {other, other_dest}};
    int count = other[0] ? 2 : 1, fixed = includes_fix(a, moves, count);
    for (int i = 0; i < count; i++) rename_guard(a, moves[i].from, moves[i].to);
    files_expand_parent(a, dest);
    const char *verb = strcmp(path_base(from), path_base(dest)) == 0 ? "Moved" : "Renamed";
    char done[1100] = "";
    if (fixed) snprintf(done, sizeof done, ", updated includes in %d file%s", fixed, plural(fixed));
    if (other[0]) app_say(a, "%s module %s and %s to %s and %s%s", verb, from, other, dest, other_dest, done);
    else app_say(a, "%s %s to %s%s", verb, from, dest, done);
    return true;
}

bool files_move(App *a, const char *from, const char *dir) {
    char dest[1100];
    bool root = !dir[0] || strcmp(dir, ".") == 0;
    if (!root && under(dir, from, strlen(from))) {
        app_say(a, "Can't move %s into itself", from);
        return false;
    }
    snprintf(dest, sizeof dest, "%s%s%s", root ? "" : dir, root ? "" : "/", path_base(from));
    return strcmp(dest, from) == 0 || files_rename(a, from, dest);
}
