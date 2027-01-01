#include <string.h>
#include "check_private.h"

static const char *const UNBOUNDED[] = {"strcpy", "strcat", "sprintf", "vsprintf", NULL};
static const char *const NOT_TYPES[] = {"return", "case", "goto", "sizeof", "else", "do", NULL};

static int word_end(const char *s, int e, int i) {
    while (i < e && check_word(s[i])) i++;
    return i;
}

static bool local(const char *s, int b, int e, int at, int len, bool array) {
    for (int i = b; i < e; i++) {
        if (!check_same(s, e, i, s + at, len) || check_field(s, b, i)) continue;
        int prev = check_back(s, i), next = check_next(s, e, i + len);
        if (prev < b) return false;
        bool typed = s[prev] == '*' || s[prev] == ',';
        if (check_word(s[prev])) {
            int start = check_start(s, b, prev);
            typed = !check_listed(s, start, prev - start + 1, NOT_TYPES);
        }
        if (!typed || check_static(s, b, i)) return false;
        if (array) return next < e && s[next] == '[';
        return next < e && strchr(";=,[", s[next]);
    }
    return false;
}

static void returns(const char *s, int b, int e, int i, Findings *f) {
    int at = check_next(s, e, i + 6);
    bool address = at < e && s[at] == '&';
    if (address) at = check_next(s, e, at + 1);
    if (at >= e || !check_word(s[at])) return;
    int len = word_end(s, e, at) - at, next = check_next(s, e, at + len);
    if (next >= e || s[next] != ';') return;
    if (address && local(s, b, e, at, len, false))
        check_add(f, at, "Returns address of local variable %.*s, which is gone once the function returns", len, s + at);
    else if (!address && local(s, b, e, at, len, true))
        check_add(f, at, "Returns local array %.*s, which is gone once the function returns", len, s + at);
}

static void strings(const char *s, int b, int e, int i, Findings *f) {
    int end = word_end(s, e, i), open = check_next(s, e, end);
    if (open >= e || s[open] != '(') return;
    if (check_same(s, e, i, "gets", 4)) {
        check_add(f, i, "Unsafe gets: it can write past the end of the buffer, use fgets");
        return;
    }
    if (!check_listed(s, i, end - i, UNBOUNDED)) return;
    int dst = check_next(s, e, open + 1), dlen = word_end(s, e, dst) - dst;
    if (!dlen || !local(s, b, e, dst, dlen, true)) return;
    int comma = check_next(s, e, dst + dlen);
    if (comma >= e || s[comma] != ',') return;
    int src = check_next(s, e, comma + 1), quote = src + 1;
    while (quote < e && s[src] == '"' && s[quote] != '"') quote++;
    if (s[src] == '"' && quote < e && s[check_next(s, e, quote + 1)] == ')') return;
    check_add(f, i, "Unsafe %.*s: it can write past the end of %.*s, use snprintf", end - i, s + i, dlen, s + dst);
}

static void condition(const char *s, int e, int i, int len, Findings *f) {
    int open = check_next(s, e, i + len);
    if (open >= e || s[open] != '(') return;
    int close = check_match(s, e, open);
    for (int k = open + 1, depth = 0; k < close; k++) {
        if (s[k] == '(' || s[k] == '[') depth++;
        if (s[k] == ')' || s[k] == ']') depth--;
        if (depth || s[k] != '=' || s[k + 1] == '=' || strchr("=!<>+-*/%&|^", s[k - 1])) continue;
        check_add(f, k, "Assignment in condition: = sets a value here, use == to compare");
        return;
    }
}

void check_danger(const char *s, int b, int e, Findings *f) {
    for (int i = b; i < e; i++) {
        if (!check_word(s[i]) || (i > b && check_word(s[i - 1]))) continue;
        if ((f->flags & CHECK_LOCALS) && check_same(s, e, i, "return", 6)) returns(s, b, e, i, f);
        if (f->flags & CHECK_STRINGS) strings(s, b, e, i, f);
        if ((f->flags & CHECK_ASSIGN) && check_same(s, e, i, "if", 2)) condition(s, e, i, 2, f);
        if ((f->flags & CHECK_ASSIGN) && check_same(s, e, i, "while", 5)) condition(s, e, i, 5, f);
        i = word_end(s, e, i) - 1;
    }
}
