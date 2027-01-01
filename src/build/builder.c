#define _GNU_SOURCE
#include <sys/stat.h>
#include "build_private.h"
#include "build.h"

#define SCAN_MAX 20000
#define SCAN_DEPTH 6
#define HIDDEN_BUILD ".xi-build"

static const struct {
    const char *file;
    int kind;
} MARKERS[] = {
    {"GNUmakefile", BUILDER_MAKE}, {"makefile", BUILDER_MAKE}, {"Makefile", BUILDER_MAKE},
    {"CMakeLists.txt", BUILDER_CMAKE}, {"meson.build", BUILDER_MESON}, {"build.ninja", BUILDER_NINJA},
    {"configure", BUILDER_CONFIGURE}, {"build.sh", BUILDER_SCRIPT},
};

static bool has(const char *dir, const char *file) {
    char path[1200];
    snprintf(path, sizeof path, "%s/%s", dir, file);
    return access(path, F_OK) == 0;
}

static int marker(const char *dir) {
    for (size_t i = 0; i < sizeof MARKERS / sizeof *MARKERS; i++)
        if (has(dir, MARKERS[i].file)) return MARKERS[i].kind;
    return BUILDER_NONE;
}

int builder_detect(const App *a, char *dir, int size) {
    snprintf(dir, size, ".");
    int kind = marker(".");
    if (kind) return kind;
    char up[600];
    snprintf(up, sizeof up, "%s", app_doc(a)->path);
    if (up[0] == '/') return BUILDER_NONE;
    for (char *slash; (slash = strrchr(up, '/'));) {
        *slash = '\0';
        if ((kind = marker(up))) {
            snprintf(dir, size, "%s", up);
            return kind;
        }
    }
    return BUILDER_NONE;
}

const char *builder_name(int kind) {
    static const char *NAMES[] = {"Single file", "Make", "CMake", "Meson", "Ninja", "configure + make", "build.sh"};
    return NAMES[kind];
}

void builder_command(int kind, const char *dir, char *cmd, int size, char *base, int base_size) {
    char q[700];
    const char *out = kind == BUILDER_CMAKE && has(dir, "build/CMakeCache.txt") ? "build" : HIDDEN_BUILD;
    long jobs = sysconf(_SC_NPROCESSORS_ONLN);
    char j[24];
    snprintf(j, sizeof j, "%ld", jobs > 0 ? jobs : 4);
    build_quote(q, sizeof q, dir);
    int n = strcmp(dir, ".") ? snprintf(cmd, size, "cd %s && ", q) : 0;
    snprintf(base, base_size, "%s", dir);
    switch (kind) {
    case BUILDER_MAKE: snprintf(cmd + n, size - n, "make -j%s", j); break;
    case BUILDER_CMAKE:
        snprintf(cmd + n, size - n, "cmake -S . -B %s -DCMAKE_BUILD_TYPE=Debug && cmake --build %s -j %s", out, out, j);
        break;
    case BUILDER_MESON:
        snprintf(cmd + n, size - n, "{ [ -f %s/build.ninja ] || meson setup %s; } && meson compile -C %s", out, out, out);
        snprintf(base, base_size, "%s/%s", dir, out);
        break;
    case BUILDER_NINJA: snprintf(cmd + n, size - n, "ninja"); break;
    case BUILDER_CONFIGURE: snprintf(cmd + n, size - n, "{ [ -f Makefile ] || ./configure; } && make -j%s", j); break;
    case BUILDER_SCRIPT: snprintf(cmd + n, size - n, "sh ./build.sh"); break;
    }
}

typedef struct {
    time_t since, newest, newest_fresh;
    char best[600], fresh[600];
    int seen;
} Scan;

static bool program_file(const char *path, const struct stat *st) {
    unsigned char head[18];
    if (!S_ISREG(st->st_mode) || !(st->st_mode & S_IXUSR) || strstr(path, ".so")) return false;
    FILE *f = fopen(path, "rb");
    size_t n = f ? fread(head, 1, sizeof head, f) : 0;
    if (f) fclose(f);
    return n == sizeof head && memcmp(head, "\177ELF", 4) == 0 && (head[16] == 2 || head[16] == 3);
}

static void scan(Scan *s, const char *dir, int depth) {
    DIR *d = opendir(dir);
    struct dirent *ent;
    while (d && (ent = readdir(d)) && s->seen++ < SCAN_MAX) {
        char path[600];
        struct stat st;
        const char *name = ent->d_name;
        if ((name[0] == '.' && strcmp(name, HIDDEN_BUILD) != 0) || strcmp(name, "CMakeFiles") == 0) continue;
        if (snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path || lstat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            if (depth < SCAN_DEPTH) scan(s, path, depth + 1);
            continue;
        }
        if (!program_file(path, &st)) continue;
        if (st.st_mtime >= s->newest) s->newest = st.st_mtime, snprintf(s->best, sizeof s->best, "%s", path);
        if (st.st_mtime >= s->since && st.st_mtime >= s->newest_fresh)
            s->newest_fresh = st.st_mtime, snprintf(s->fresh, sizeof s->fresh, "%s", path);
    }
    if (d) closedir(d);
}

bool builder_program(const char *dir, time_t since, char *out, int size) {
    Scan s = {.since = since};
    scan(&s, dir, 0);
    const char *found = s.fresh[0] ? s.fresh : s.best;
    snprintf(out, size, "%s%s", strchr("/.", found[0]) ? "" : "./", found);
    return found[0] != '\0';
}
