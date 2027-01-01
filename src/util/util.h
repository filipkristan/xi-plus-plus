#ifndef UTIL_H
#define UTIL_H

#include <string.h>
#include "raylib.h"

static inline bool key(int k) {
    return IsKeyPressed(k) || IsKeyPressedRepeat(k);
}

static inline int clamp(int x, int lo, int hi) {
    return x < lo ? lo : x > hi ? hi : x;
}

static inline const char *plural(int n) {
    return n == 1 ? "" : "s";
}

static inline const char *path_base(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

#endif
