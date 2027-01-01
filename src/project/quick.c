#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "project.h"
#include "util.h"

#define FILES_MAX 5000
#define DEPTH_MAX 16

typedef struct {
    int file, score;
} Match;

static char **files;
static int nfiles;
static Match matches[QUICK_SHOWN];
static int nmatches;

static void walk(const char *dir, int depth) {
    DIR *d = opendir(dir[0] ? dir : ".");
    struct dirent *ent;
    if (!d) return;
    while ((ent = readdir(d)) && nfiles < FILES_MAX) {
        char path[512];
        struct stat st;
        if (ent->d_name[0] == '.') continue;
        if (snprintf(path, sizeof path, "%s%s%s", dir, dir[0] ? "/" : "", ent->d_name) >= (int)sizeof path) continue;
        if (lstat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode) && depth < DEPTH_MAX) walk(path, depth + 1);
        else if (S_ISREG(st.st_mode)) files[nfiles++] = strdup(path);
    }
    closedir(d);
}

static int by_path(const void *x, const void *y) {
    return strcmp(*(char *const *)x, *(char *const *)y);
}

void quick_scan(void) {
    quick_free();
    files = malloc(FILES_MAX * sizeof *files);
    if (!files) return;
    walk("", 0);
    qsort(files, nfiles, sizeof *files, by_path);
    quick_filter("");
}

static int score(const char *path, const char *query) {
    const char *base = path_base(path);
    int total = 0, run = 0, i = 0;
    for (const char *q = query; *q; q++) {
        int c = tolower((unsigned char)*q);
        while (path[i] && tolower((unsigned char)path[i]) != c) i++, run = 0;
        if (!path[i]) return -1;
        run++;
        total += run * 4 + (path + i >= base ? 6 : 0) + (i == 0 || path[i - 1] == '/' || path[i - 1] == '_' ? 8 : 0);
        i++;
    }
    return total * 64 - (int)strlen(path);
}

void quick_filter(const char *query) {
    nmatches = 0;
    for (int f = 0; f < nfiles; f++) {
        int s = score(files[f], query), at = nmatches;
        if (s < 0) continue;
        while (at > 0 && matches[at - 1].score < s) at--;
        if (at >= QUICK_SHOWN) continue;
        int n = nmatches < QUICK_SHOWN ? nmatches : QUICK_SHOWN - 1;
        memmove(matches + at + 1, matches + at, (n - at) * sizeof *matches);
        matches[at] = (Match){f, s};
        if (nmatches < QUICK_SHOWN) nmatches++;
    }
}

int quick_count(void) {
    return nmatches;
}

const char *quick_result(int i) {
    return i >= 0 && i < nmatches ? files[matches[i].file] : "";
}

void quick_free(void) {
    for (int i = 0; i < nfiles; i++) free(files[i]);
    free(files);
    files = NULL;
    nfiles = nmatches = 0;
}
