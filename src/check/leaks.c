#include <ctype.h>
#include <string.h>
#include "check_private.h"

enum { USE_READ, USE_ESCAPE, USE_REPLACED };

typedef struct {
    const char *name, *kind, *verb, *release;
} Allocator;

static const Allocator ALLOCATORS[] = {
    {"malloc", "memory", "allocated", "freed"},  {"calloc", "memory", "allocated", "freed"},
    {"realloc", "memory", "allocated", "freed"}, {"strdup", "memory", "allocated", "freed"},
    {"strndup", "memory", "allocated", "freed"}, {"fopen", "file", "opened", "closed"},
    {"popen", "file", "opened", "closed"},       {"tmpfile", "file", "opened", "closed"},
    {"opendir", "folder", "opened", "closed"},
};

static const char *const KEEPS[] = {
    "strcpy", "strncpy", "strcat", "strncat", "memcpy", "memmove", "memset", "memcmp", "sprintf", "snprintf",
    "vsnprintf", "vsprintf", "printf", "fprintf", "vfprintf", "fputs", "fputc", "putc", "fgets", "fgetc",
    "getc", "fread", "fwrite", "fscanf", "sscanf", "fseek", "ftell", "fflush", "rewind", "feof", "ferror",
    "strlen", "strcmp", "strncmp", "strchr", "strrchr", "strstr", "strspn", "strcspn", "puts", "readdir",
    "atoi", "atol", "atof", "strtol", "strtoul", "strtod", "fileno", "assert", "isalpha", "isdigit", NULL,
};
static const char *const RETURNS_DEST[] = {"strcpy", "strncpy", "strcat", "strncat", "memcpy", "memmove", "memset", NULL};
static const char *const KEYWORDS[] = {"if", "while", "for", "switch", "return", "sizeof", NULL};

static const Allocator *allocator_at(const char *s, int e, int i) {
    for (int k = 0; k < (int)(sizeof ALLOCATORS / sizeof *ALLOCATORS); k++) {
        int len = (int)strlen(ALLOCATORS[k].name);
        if (!check_same(s, e, i, ALLOCATORS[k].name, len)) continue;
        int open = check_next(s, e, i + len);
        return open < e && s[open] == '(' ? &ALLOCATORS[k] : NULL;
    }
    return NULL;
}

const char *check_allocator(const char *s, int e, int i) {
    const Allocator *al = allocator_at(s, e, i);
    return al ? al->name : NULL;
}

static bool pointer_decl(const char *s, int b, int at) {
    int d = check_back(s, at);
    if (d < b || s[d] != '*') return false;
    while (d >= b && (s[d] == '*' || isspace((unsigned char)s[d]))) d--;
    return d >= b && (check_word(s[d]) || s[d] == ',') && !check_static(s, b, at);
}

static bool declared(const char *s, int b, int limit, const char *name, int len) {
    for (int i = b; i < limit; i++)
        if (check_same(s, limit, i, name, len) && pointer_decl(s, b, i)) return true;
    return false;
}

static bool target(const char *s, int b, int i, int *var, int *len) {
    int j = check_back(s, i);
    if (j >= b && s[j] == ')') j = check_back(s, check_open(s, b, j));
    if (j <= b || s[j] != '=' || strchr("=!<>+-*/%&|^", s[j - 1])) return false;
    int k = check_back(s, j);
    if (k < b || !check_word(s[k])) return false;
    *var = check_start(s, b, k);
    *len = k - *var + 1;
    if (check_field(s, b, *var)) return false;
    int c = check_back(s, *var);
    if (c >= b && s[c] == '*') return pointer_decl(s, b, *var);
    if (c >= b && check_word(s[c])) return !check_same(s, *var, check_start(s, b, c), "return", 6) && !check_static(s, b, *var);
    return declared(s, b, *var, s + *var, *len);
}

static bool in_rest(const char *s, int from, int to, const char *name, int len) {
    for (int i = from; i < to; i++)
        if (check_same(s, to, i, name, len)) return true;
    return false;
}

static int called(const char *s, int b, int u, int prev) {
    for (int i = u - 1, depth = 0; i >= b; i--) {
        if (s[i] == ')') depth++;
        if (s[i] == '(' && depth > 0) {
            depth--;
            continue;
        }
        if (!depth && (s[i] == ';' || s[i] == '{' || s[i] == '}')) return -1;
        if (s[i] != '(') continue;
        int fn = check_back(s, i);
        if (fn < b || !check_word(s[fn])) continue;
        int start = check_start(s, b, fn), len = fn - start + 1;
        if (check_listed(s, start, len, KEYWORDS)) return -1;
        if (!check_listed(s, start, len, KEEPS)) return USE_ESCAPE;
        return check_listed(s, start, len, RETURNS_DEST) && prev == i ? -1 : USE_READ;
    }
    return -1;
}

static bool initializer(const char *s, int b, int u) {
    for (int i = u - 1, depth = 0; i >= b; i--) {
        if (s[i] == '}') depth++;
        if (s[i] != '{') continue;
        if (depth-- > 0) continue;
        int before = check_back(s, i);
        return before >= b && (s[before] == '=' || s[before] == ',');
    }
    return false;
}

static int use_of(const char *s, int b, int e, int u, int len) {
    int next = check_next(s, e, u + len), prev = check_back(s, u);
    bool deref = prev >= b && s[prev] == '*';
    if (next + 1 < e && s[next] == '=' && s[next + 1] != '=' && !deref) {
        int semi = next;
        while (semi < e && s[semi] != ';') semi++;
        return in_rest(s, next, semi, s + u, len) ? USE_ESCAPE : USE_REPLACED;
    }
    int call = called(s, b, u, prev);
    if (call >= 0) return call;
    if (deref || s[next] == '[' || (s[next] == '-' && s[next + 1] == '>')) return USE_READ;
    if (initializer(s, b, u)) return USE_ESCAPE;
    int st = check_statement(s, b, u);
    for (int i = st; i < u; i++) {
        if (check_same(s, u, i, "return", 6)) return USE_ESCAPE;
        if (s[i] == '=' && s[i + 1] != '=' && i > st && !strchr("=!<>", s[i - 1])) return USE_ESCAPE;
    }
    return USE_READ;
}

static int fate_of(const char *s, int b, int e, int from, int var, int len) {
    for (int u = from; u < e; u++) {
        if (!check_same(s, e, u, s + var, len) || check_field(s, b, u)) continue;
        int use = use_of(s, b, e, u, len);
        if (use != USE_READ) return use;
    }
    return USE_READ;
}

void check_leaks(const char *s, int b, int e, Findings *f) {
    for (int i = b; i < e; i++) {
        if (i > b && check_word(s[i - 1])) continue;
        const Allocator *al = allocator_at(s, e, i);
        int var, len;
        if (!al || !target(s, b, i, &var, &len)) continue;
        int after = check_match(s, e, check_next(s, e, i + (int)strlen(al->name))) + 1;
        int fate = fate_of(s, b, e, after, var, len);
        if (fate == USE_ESCAPE) continue;
        check_add(f, var, "Possible %s leak: %.*s is %s with %s but %s%s", al->kind, len, s + var, al->verb, al->name,
                  fate == USE_REPLACED ? "overwritten before it is " : "never ", al->release);
    }
}
