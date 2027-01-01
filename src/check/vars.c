#include <ctype.h>
#include <string.h>
#include "check_private.h"

static const char *const TYPES[] = {
    "int", "char", "short", "long", "float", "double", "unsigned", "signed", "bool", "_Bool", "FILE",
    "size_t", "ssize_t", "off_t", "ptrdiff_t", "intptr_t", "uintptr_t", "time_t", "pid_t", "int8_t", "int16_t",
    "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", NULL,
};
static const char *const QUALIFIERS[] = {"const", "volatile", "register", NULL};
static const char *const TAGS[] = {"struct", "union", "enum", NULL};
static const char *const STOPS[] = {
    "static", "extern", "typedef", "return", "goto", "case", "default", "else", "do", "break",
    "continue", "if", "while", "for", "switch", "sizeof", NULL,
};
static const char *const FILLS[] = {
    "va_start", "va_copy", "FD_ZERO", "sigemptyset", "sigfillset", "pthread_mutex_init", "pthread_cond_init",
    "pipe", "setjmp", "sigsetjmp", "gettimeofday", "clock_gettime", NULL,
};

typedef struct {
    int var, len;
    bool scalar;
} Declarator;

static int word_end(const char *s, int e, int i) {
    while (i < e && check_word(s[i])) i++;
    return i;
}

static int skip_to(const char *s, int e, int i) {
    for (int depth = 0; i < e; i++) {
        if (strchr("([{", s[i])) depth++;
        if (strchr(")]}", s[i]) && --depth < 0) return e;
        if (!depth && (s[i] == ',' || s[i] == ';')) return i;
    }
    return e;
}

static bool scalar(const char *s, int i, int end) {
    return check_listed(s, i, end - i, TYPES);
}

static bool typeish(const char *s, int i, int end) {
    return scalar(s, i, end) || (end - i > 2 && s[end - 2] == '_' && s[end - 1] == 't');
}

static bool called_by(const char *s, int b, int prev, const char *const *list) {
    if (prev < b || s[prev] != '(') return false;
    int fn = check_back(s, prev);
    if (fn < b || !check_word(s[fn])) return false;
    int start = check_start(s, b, fn);
    return list ? check_listed(s, start, fn - start + 1, list) : !check_listed(s, start, fn - start + 1, STOPS);
}

static bool after_word(const char *s, int b, int prev, const char *w) {
    return prev >= b && check_word(s[prev]) && check_same(s, prev + 1, check_start(s, b, prev), w, (int)strlen(w));
}

static void first_use(const char *s, int b, int e, int from, const Declarator *d, Findings *f) {
    for (int u = from; u < e; u++) {
        if (!check_same(s, e, u, s + d->var, d->len) || check_field(s, b, u)) continue;
        int prev = check_back(s, u), next = check_next(s, e, u + d->len);
        if (after_word(s, b, prev, "sizeof") || (prev >= b && s[prev] == '(' && after_word(s, b, check_back(s, prev), "sizeof"))) continue;
        if (prev >= b && s[prev] == '&' && !(prev > b && s[prev - 1] == '&')) return;
        if (prev >= b && check_word(s[prev]) && !after_word(s, b, prev, "return")) return;
        bool deref = prev >= b && s[prev] == '*';
        if (next + 1 < e && s[next] == '=' && s[next + 1] != '=' && !deref) return;
        if (next < e && s[next] == '.') return;
        if (called_by(s, b, prev, FILLS)) return;
        if (!d->scalar && (called_by(s, b, prev, NULL) || (prev >= b && s[prev] == ','))) return;
        check_add(f, u, "Possibly uninitialized: %.*s is used before it is given a value", d->len, s + d->var);
        return;
    }
}

static bool used(const char *s, int b, int e, int from, const Declarator *d) {
    for (int u = from; u < e; u++)
        if (check_same(s, e, u, s + d->var, d->len) && !check_field(s, b, u)) return true;
    return false;
}

static int type_words(const char *s, int e, int i, int *types, bool *simple) {
    *simple = true;
    while (i < e && check_word(s[i]) && !isdigit((unsigned char)s[i])) {
        int end = word_end(s, e, i), len = end - i;
        if (check_listed(s, i, len, STOPS)) return -1;
        if (check_listed(s, i, len, QUALIFIERS)) {
            i = check_next(s, e, end);
            continue;
        }
        bool tag = check_listed(s, i, len, TAGS);
        if (tag) {
            i = check_next(s, e, end);
            if (i >= e || !check_word(s[i])) return -1;
            end = word_end(s, e, i);
        } else if (*types && !typeish(s, i, end)) {
            return i;
        }
        bool more = !tag && typeish(s, i, end);
        *simple = *simple && !tag && scalar(s, i, end);
        ++*types;
        i = check_next(s, e, end);
        if (!more) return i;
    }
    return i;
}

static void declarator_done(const char *s, int b, int e, int from, const Declarator *d, bool bare, Findings *f) {
    if (check_macro(f, s + d->var, d->len)) return;
    bool any = used(s, b, e, from, d);
    if (!any && (f->flags & CHECK_UNUSED_VARS)) check_add(f, d->var, "Unused variable: %.*s is never used", d->len, s + d->var);
    if (any && bare && (f->flags & CHECK_UNINIT)) first_use(s, b, e, from, d, f);
}

static void declaration(const char *s, int b, int e, int st, Findings *f) {
    int types = 0;
    bool simple;
    int i = type_words(s, e, check_next(s, e, st), &types, &simple);
    if (i < 0 || !types) return;
    for (;;) {
        bool pointer = false;
        while (i < e && (s[i] == '*' || isspace((unsigned char)s[i]))) pointer |= s[i++] == '*';
        if (check_same(s, e, i, "const", 5)) {
            i += 5;
            continue;
        }
        if (i >= e || !check_word(s[i]) || isdigit((unsigned char)s[i])) return;
        Declarator d = {i, word_end(s, e, i) - i, simple || pointer};
        i = check_next(s, e, d.var + d.len);
        if (i >= e || s[i] == '(') return;
        bool bare = s[i] == ',' || s[i] == ';';
        if (!bare && s[i] != '=' && s[i] != '[') return;
        if (!bare) i = skip_to(s, e, i);
        if (i >= e) return;
        declarator_done(s, b, e, i, &d, bare, f);
        if (s[i] == ';') return;
        i++;
    }
}

static bool aggregate(const char *s, int b, int brace) {
    int prev = check_back(s, brace);
    if (prev >= b && (s[prev] == '=' || s[prev] == ',')) return true;
    for (int k = 0; k < 2 && prev >= b && check_word(s[prev]); k++) {
        int start = check_start(s, b, prev);
        if (check_listed(s, start, prev - start + 1, TAGS)) return true;
        prev = check_back(s, start);
    }
    return false;
}

void check_vars(const char *s, int b, int e, Findings *f) {
    declaration(s, b, e, b, f);
    for (int i = b; i < e; i++) {
        if (s[i] == '{' && aggregate(s, b, i)) i = check_match(s, e, i);
        if (i < e && (s[i] == ';' || s[i] == '{' || s[i] == '}')) declaration(s, b, e, i + 1, f);
    }
}
