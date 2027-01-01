#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "project.h"
#include "util.h"

#define PATH_SIZE 1024
#define PARTS_MAX 128
#define WALK_DEPTH 16
#define WALK_FILES 5000

typedef struct {
    char from[PATH_SIZE], to[PATH_SIZE];
} Absolute;

typedef struct {
    const Absolute *moves;
    int count;
    char old_dir[PATH_SIZE], new_dir[PATH_SIZE];
} Includer;

static void normalize(const char *path, char *out, int size) {
    char buf[2 * PATH_SIZE], *parts[PARTS_MAX], *save;
    int n = 0, len = 0;
    snprintf(buf, sizeof buf, "%s", path);
    for (char *p = strtok_r(buf, "/", &save); p; p = strtok_r(NULL, "/", &save)) {
        if (strcmp(p, ".") == 0) continue;
        if (strcmp(p, "..") == 0) n -= n > 0;
        else if (n < PARTS_MAX) parts[n++] = p;
    }
    out[0] = '\0';
    for (int i = 0; i < n && len < size; i++) len += snprintf(out + len, size - len, "/%s", parts[i]);
    if (!n) snprintf(out, size, "/");
}

static void absolute(const App *a, const char *path, char *out, int size) {
    char joined[2 * PATH_SIZE];
    snprintf(joined, sizeof joined, "%s/%s", path[0] == '/' ? "" : a->root, path);
    normalize(joined, out, size);
}

static bool under(const char *path, const char *dir, size_t n) {
    return strncmp(path, dir, n) == 0 && (path[n] == '\0' || path[n] == '/');
}

static bool map(const Absolute *moves, int count, bool back, const char *path, char *out, int size) {
    for (int i = 0; i < count; i++) {
        const char *src = back ? moves[i].to : moves[i].from, *dst = back ? moves[i].from : moves[i].to;
        size_t n = strlen(src);
        if (!under(path, src, n)) continue;
        snprintf(out, size, "%s%s", dst, path + n);
        return true;
    }
    snprintf(out, size, "%s", path);
    return false;
}

static void dir_of(const char *path, char *out, int size) {
    snprintf(out, size, "%s", path);
    char *slash = strrchr(out, '/');
    if (slash && slash != out) *slash = '\0';
    else snprintf(out, size, "/");
}

static void relative(const char *dir, const char *target, char *out, int size) {
    int i = 0, common = 0, len = 0;
    while (dir[i] && dir[i] == target[i]) {
        if (dir[i] == '/') common = i;
        i++;
    }
    if (!dir[i] && target[i] == '/') common = i;
    out[0] = '\0';
    for (const char *s = dir + common; *s && len < size; s++)
        if (*s == '/') len += snprintf(out + len, size - len, "../");
    if (len < size) snprintf(out + len, size - len, "%s", target + common + 1);
}

static bool bare_name(const Includer *c, const char *name, char *out, int size) {
    for (int i = 0; i < c->count; i++) {
        const char *from = path_base(c->moves[i].from), *to = path_base(c->moves[i].to);
        if (strcmp(from, name) != 0 || strcmp(from, to) == 0) continue;
        snprintf(out, size, "%s", to);
        return true;
    }
    return false;
}

static bool fix_include(const char *line, int len, char *out, int size, void *ctx) {
    static const char KEY[] = "#include \"";
    const Includer *c = ctx;
    int i = 0, k = (int)strlen(KEY);
    while (i < len && (line[i] == ' ' || line[i] == '\t')) i++;
    if (len - i <= k || memcmp(line + i, KEY, k) != 0) return false;
    const char *name = line + i + k, *quote = memchr(name, '"', len - i - k);
    if (!quote || quote == name) return false;
    char x[512], joined[2 * PATH_SIZE], old_target[PATH_SIZE], new_target[PATH_SIZE], fixed[PATH_SIZE];
    snprintf(x, sizeof x, "%.*s", (int)(quote - name), name);
    snprintf(joined, sizeof joined, "%s/%s", c->old_dir, x);
    normalize(joined, old_target, sizeof old_target);
    bool moved = map(c->moves, c->count, false, old_target, new_target, sizeof new_target);
    bool here = moved ? access(new_target, F_OK) == 0 : access(old_target, F_OK) == 0;
    if (here && (moved || strcmp(c->old_dir, c->new_dir) != 0)) relative(c->new_dir, new_target, fixed, sizeof fixed);
    else if (here || strchr(x, '/') || !bare_name(c, x, fixed, sizeof fixed)) return false;
    if (strcmp(fixed, x) == 0) return false;
    snprintf(out, size, "%.*s%s%s\"%.*s", i, line, KEY, fixed, (int)(line + len - quote - 1), quote + 1);
    return true;
}

static bool source(const char *name) {
    const char *dot = strrchr(name, '.');
    return dot && (strcmp(dot, ".c") == 0 || strcmp(dot, ".h") == 0);
}

static int walk(App *a, Includer *c, const char *dir, int depth, int *budget) {
    DIR *d = opendir(dir[0] ? dir : ".");
    if (!d) return 0;
    int changed = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) && *budget > 0) {
        char path[PATH_SIZE], full[PATH_SIZE], old[PATH_SIZE];
        struct stat st;
        if (ent->d_name[0] == '.') continue;
        snprintf(path, sizeof path, "%s%s%s", dir, dir[0] ? "/" : "", ent->d_name);
        if (lstat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode) && depth < WALK_DEPTH) changed += walk(a, c, path, depth + 1, budget);
        if (!S_ISREG(st.st_mode) || !source(ent->d_name)) continue;
        --*budget;
        absolute(a, path, full, sizeof full);
        dir_of(full, c->new_dir, sizeof c->new_dir);
        map(c->moves, c->count, true, full, old, sizeof old);
        dir_of(old, c->old_dir, sizeof c->old_dir);
        changed += retext(a, path, fix_include, c);
    }
    closedir(d);
    return changed;
}

int includes_fix(App *a, const Move *moves, int count) {
    Absolute abs[2];
    Includer c = {abs, count < 2 ? count : 2, "", ""};
    for (int i = 0; i < c.count; i++) {
        absolute(a, moves[i].from, abs[i].from, sizeof abs[i].from);
        absolute(a, moves[i].to, abs[i].to, sizeof abs[i].to);
    }
    int budget = WALK_FILES;
    return walk(a, &c, "", 0, &budget);
}
