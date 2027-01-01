#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "check_private.h"

static const char *const RELEASES[] = {"free", "fclose", "pclose", "closedir", NULL};
static const char *const ENDS[] = {"return", "break", "continue", "goto", NULL};
static const char *const FATAL[] = {"exit", "abort", "fatal", "die", "panic", "error", "fail", NULL};

static int release_at(const char *s, int e, int i, int *arg, int *len) {
    for (const char *const *r = RELEASES; *r; r++) {
        int n = (int)strlen(*r);
        if (!check_same(s, e, i, *r, n)) continue;
        int open = check_next(s, e, i + n);
        if (open >= e || s[open] != '(') return 0;
        *arg = check_next(s, e, open + 1);
        int end = *arg;
        while (end < e && check_word(s[end])) end++;
        *len = end - *arg;
        int close = check_next(s, e, end);
        return *len && close < e && s[close] == ')' ? n : 0;
    }
    return 0;
}

static int enclosing(const char *s, int b, int i) {
    for (int depth = 0; i >= b; i--) {
        if (s[i] == '}') depth++;
        if (s[i] == '{' && depth-- == 0) return i;
    }
    return -1;
}

static bool fatal_call(const char *s, int to, int i) {
    if (!check_word(s[i]) || (i > 0 && check_word(s[i - 1]))) return false;
    int end = i;
    while (end < to && check_word(s[end])) end++;
    if (check_next(s, to, end) >= to || s[check_next(s, to, end)] != '(') return false;
    char name[64];
    snprintf(name, sizeof name, "%.*s", end - i < 63 ? end - i : 63, s + i);
    for (char *c = name; *c; c++) *c = (char)tolower((unsigned char)*c);
    for (const char *const *w = FATAL; *w; w++)
        if (strstr(name, *w)) return true;
    return false;
}

static int block_end(const char *s, int from, int to) {
    for (int i = from, depth = 0; i < to; i++) {
        if (s[i] == '{') depth++;
        if (s[i] == '}') depth--;
        if (depth > 0) continue;
        for (const char *const *w = ENDS; *w; w++)
            if (check_same(s, to, i, *w, (int)strlen(*w))) return i;
        if (fatal_call(s, to, i)) return i;
    }
    return -1;
}

static int scope_end(const char *s, int b, int e, int call, int arg, int len) {
    for (int i = call - 1; i >= b; i--) {
        if (!check_same(s, call, i, s + arg, len) || check_field(s, b, i)) continue;
        int prev = check_back(s, i);
        bool decl = prev >= b && (s[prev] == '*' || s[prev] == ',' || check_word(s[prev]));
        if (decl && check_word(s[prev]) && check_same(s, prev + 1, check_start(s, b, prev), "return", 6)) decl = false;
        if (!decl) continue;
        int open = enclosing(s, b, i);
        return open >= b ? check_match(s, e, open) : e;
    }
    return e;
}

static int skip_else(const char *s, int e, int i) {
    int at = check_next(s, e, i);
    if (!check_same(s, e, at, "else", 4)) return i;
    at = check_next(s, e, at + 4);
    if (at < e && s[at] == '{') return check_match(s, e, at) + 1;
    while (at < e && s[at] != ';') at++;
    return at + 1;
}

static int line_of(const char *s, int at) {
    int line = 1;
    for (int i = 0; i < at; i++) line += s[i] == '\n';
    return line;
}

static bool sized(const char *s, int b, int prev) {
    if (prev < b || s[prev] != '(') return false;
    int fn = check_back(s, prev);
    return fn >= b && check_word(s[fn]) && check_same(s, fn + 1, check_start(s, b, fn), "sizeof", 6);
}

static void report(const char *s, int b, int e, int u, int call, int arg, int len, Findings *f) {
    int prev = check_back(s, u), again, alen;
    bool freed = s[call] == 'f' && s[call + 1] == 'r';
    int fn = prev >= b && s[prev] == '(' && check_back(s, prev) >= b ? check_start(s, b, check_back(s, prev)) : -1;
    bool twice = fn >= b && release_at(s, e, fn, &again, &alen) && again == u;
    const char *format = twice ? "Double %s: %.*s was already %s on line %d" : "Use after %s: %.*s is used after it was %s on line %d";
    check_add(f, u, format, freed ? "free" : "close", len, s + arg, freed ? "freed" : "closed", line_of(s, call));
}

static void after_release(const char *s, int b, int e, int call, int arg, int len, Findings *f) {
    int semi = arg;
    while (semi < e && s[semi] != ';') semi++;
    int open = enclosing(s, b, call), close = open >= b ? check_match(s, e, open) : e;
    int to = scope_end(s, b, e, call, arg, len), stop = block_end(s, semi, to);
    if (stop >= 0) to = stop;
    for (int u = skip_else(s, e, semi + 1); u < to; u++) {
        if (u == close) u = skip_else(s, e, close + 1);
        if (u >= to || !check_same(s, to, u, s + arg, len) || check_field(s, b, u)) continue;
        int next = check_next(s, e, u + len), prev = check_back(s, u);
        if (next + 1 < e && s[next] == '=' && s[next + 1] != '=' && !(prev >= b && s[prev] == '*')) return;
        if (prev >= b && s[prev] == '&' && !(prev > b && s[prev - 1] == '&')) return;
        if (prev >= b && check_word(s[prev]) && !check_same(s, prev + 1, check_start(s, b, prev), "return", 6)) return;
        if (sized(s, b, prev) || (prev >= b && strchr("&|!", s[prev])) || (next < e && strchr("&|?", s[next]))) continue;
        report(s, b, e, u, call, arg, len, f);
        return;
    }
}

void check_frees(const char *s, int b, int e, Findings *f) {
    for (int i = b; i < e; i++) {
        if (i > b && check_word(s[i - 1])) continue;
        int arg, len;
        if (!release_at(s, e, i, &arg, &len) || check_field(s, b, arg)) continue;
        after_release(s, b, e, i, arg, len, f);
        i = arg + len;
    }
}
