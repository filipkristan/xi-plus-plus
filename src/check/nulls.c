#include <string.h>
#include "check_private.h"

static const char *const DEREFS[] = {
    "strcpy", "strncpy", "strcat", "strncat", "memcpy", "memmove", "memset", "sprintf", "snprintf", "vsnprintf",
    "fprintf", "vfprintf", "fputs", "fputc", "putc", "fgets", "fgetc", "getc", "fread", "fwrite", "fscanf",
    "fseek", "ftell", "fflush", "rewind", "feof", "strlen", "strcmp", "strchr", "readdir", "fileno", NULL,
};
static const char *const GUARDS[] = {"if", "while", "for", "assert", "return", NULL};

static int assigned(const char *s, int b, int i, int *len) {
    int j = check_back(s, i);
    if (j >= b && s[j] == ')') j = check_back(s, check_open(s, b, j));
    if (j <= b || s[j] != '=' || strchr("=!<>+-*/%&|^", s[j - 1])) return -1;
    int k = check_back(s, j);
    if (k < b || !check_word(s[k])) return -1;
    int var = check_start(s, b, k);
    *len = k - var + 1;
    return check_field(s, b, var) ? -1 : var;
}

static int caller(const char *s, int b, int u) {
    for (int i = u - 1, depth = 0; i >= b; i--) {
        if (s[i] == ')') depth++;
        if (s[i] == '(' && depth-- == 0) {
            int fn = check_back(s, i);
            if (fn < b || !check_word(s[fn])) {
                depth = 0;
                continue;
            }
            return check_start(s, b, fn);
        }
        if (depth <= 0 && (s[i] == ';' || s[i] == '{' || s[i] == '}')) return -1;
    }
    return -1;
}

static bool guarded(const char *s, int b, int u) {
    for (int i = u - 1, depth = 0; i >= b; i--) {
        if (s[i] == ')') depth++;
        if (s[i] == '(' && depth > 0) {
            depth--;
            continue;
        }
        if (s[i] == '?') return true;
        if (!depth && (s[i] == ';' || s[i] == '{' || s[i] == '}')) return false;
        if (s[i] == '(') {
            int fn = check_back(s, i);
            if (fn >= b && check_word(s[fn])) {
                int start = check_start(s, b, fn);
                if (check_listed(s, start, fn - start + 1, GUARDS)) return true;
            }
        }
    }
    return false;
}

static bool risky(const char *s, int b, int e, int u, int len) {
    int prev = check_back(s, u), next = check_next(s, e, u + len);
    if (prev >= b && s[prev] == '!') return false;
    if (next + 1 < e && (s[next] == '=' || s[next] == '!') && s[next + 1] == '=') return false;
    if (guarded(s, b, u)) return false;
    if ((prev >= b && s[prev] == '*') || s[next] == '[' || (s[next] == '-' && s[next + 1] == '>')) return true;
    int fn = caller(s, b, u);
    if (fn < 0) return false;
    int end = fn;
    while (end < e && check_word(s[end])) end++;
    return check_listed(s, fn, end - fn, DEREFS);
}

void check_nulls(const char *s, int b, int e, Findings *f) {
    for (int i = b; i < e; i++) {
        if (i > b && check_word(s[i - 1])) continue;
        const char *name = check_allocator(s, e, i);
        int len, var;
        if (!name || guarded(s, b, i) || (var = assigned(s, b, i, &len)) < 0) continue;
        int from = check_match(s, e, check_next(s, e, i + (int)strlen(name))) + 1;
        for (int u = from; u < e; u++) {
            if (!check_same(s, e, u, s + var, len) || check_field(s, b, u)) continue;
            int next = check_next(s, e, u + len);
            if (next + 1 < e && s[next] == '=' && s[next + 1] != '=') break;
            if (risky(s, b, e, u, len))
                check_add(f, u, "Missing NULL check: %.*s from %s is used before checking it for NULL", len, s + var, name);
            break;
        }
    }
}
