#define _GNU_SOURCE
#include "build_private.h"
#include "check.h"

static char seen[MAX_FILES][PATH_MAX];
static int nseen;
static char sources[2048];
static int nsources;

static void visit(const char *path);

int build_source_count(void) {
    return nsources;
}

int build_seen_count(void) {
    return nseen;
}

const char *build_seen(int i) {
    return seen[i];
}

void build_quote(char *out, int size, const char *s) {
    int n = 0;
    out[n++] = '\'';
    for (; *s && n < size - 6; s++) {
        if (*s == '\'') n += snprintf(out + n, size - n, "'\\''");
        else out[n++] = *s;
    }
    out[n++] = '\'';
    out[n] = '\0';
}

static bool ends_with(const char *s, const char *end) {
    size_t n = strlen(s), m = strlen(end);
    return n >= m && strcmp(s + n - m, end) == 0;
}

static void dir_of(const char *path, char *dir, int size) {
    snprintf(dir, size, "%s", path);
    char *slash = strrchr(dir, '/');
    if (slash) *slash = '\0';
    else snprintf(dir, size, ".");
}

static void visit_include(const char *dir, const char *name) {
    char inc[1300];
    snprintf(inc, sizeof inc, "%s/%s", dir, name);
    if (access(inc, R_OK) == 0) visit(inc);
    if (!ends_with(inc, ".h")) return;
    inc[strlen(inc) - 1] = 'c';
    if (access(inc, R_OK) == 0) visit(inc);
}

static void visit(const char *path) {
    char real[PATH_MAX];
    if (!realpath(path, real) || nseen == MAX_FILES) return;
    for (int i = 0; i < nseen; i++)
        if (strcmp(seen[i], real) == 0) return;
    snprintf(seen[nseen++], PATH_MAX, "%s", real);
    if (ends_with(path, ".c")) {
        char q[1300];
        build_quote(q, sizeof q, path);
        size_t n = strlen(sources);
        snprintf(sources + n, sizeof sources - n, " %s", q);
        nsources++;
    }

    char dir[1100], line[512];
    dir_of(path, dir, sizeof dir);
    FILE *f = fopen(path, "r");
    while (f && fgets(line, sizeof line, f)) {
        char *s = line + strspn(line, " \t");
        if (*s != '#') continue;
        s += 1 + strspn(s + 1, " \t");
        if (strncmp(s, "include", 7) != 0) continue;
        s += 7 + strspn(s + 7, " \t");
        char *end = *s == '"' ? strchr(s + 1, '"') : NULL;
        if (!end) continue;
        *end = '\0';
        visit_include(dir, s + 1);
    }
    if (f) fclose(f);
}

void build_c_command(const char *path, const char *std, const char *out, char *cmd, int size, bool sanitize) {
    nseen = nsources = 0;
    sources[0] = '\0';
    visit(path);
    snprintf(cmd, size, "cc -std=%s -Wall -g%s%s -o %s -lm", std, sanitize ? SANITIZE_FLAGS : "", sources, out);
}
