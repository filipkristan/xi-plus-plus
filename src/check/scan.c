#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "check_private.h"

static int blank(char *s, int n, int i, int end) {
    for (; i < end && i < n; i++)
        if (s[i] != '\n') s[i] = ' ';
    return i;
}

static int quoted(char *s, int n, int i) {
    int j = i + 1;
    while (j < n && s[j] != s[i] && s[j] != '\n') j += s[j] == '\\' ? 2 : 1;
    blank(s, n, i + 1, j);
    return j < n ? j + 1 : n;
}

void check_strip(char *s, int n, bool keep_preprocessor) {
    bool line_start = true;
    for (int i = 0; i < n;) {
        int j = i + 2;
        if (s[i] == '/' && i + 1 < n && s[i + 1] == '/') {
            while (j < n && s[j] != '\n') j++;
            i = blank(s, n, i, j);
        } else if (s[i] == '/' && i + 1 < n && s[i + 1] == '*') {
            while (j + 1 < n && !(s[j] == '*' && s[j + 1] == '/')) j++;
            i = blank(s, n, i, j + 2);
        } else if (s[i] == '"' || s[i] == '\'') {
            i = quoted(s, n, i);
        } else if (s[i] == '#' && line_start && !keep_preprocessor) {
            j = i;
            while (j < n && !(s[j] == '\n' && s[j - 1] != '\\')) j++;
            i = blank(s, n, i, j);
        } else {
            line_start = s[i] == '\n' || (line_start && (s[i] == ' ' || s[i] == '\t'));
            i++;
        }
    }
}

bool check_word(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

int check_back(const char *s, int i) {
    i--;
    while (i >= 0 && isspace((unsigned char)s[i])) i--;
    return i;
}

int check_next(const char *s, int n, int i) {
    while (i < n && isspace((unsigned char)s[i])) i++;
    return i;
}

int check_match(const char *s, int n, int i) {
    char open = s[i], close = open == '(' ? ')' : open == '[' ? ']' : '}';
    for (int depth = 0; i < n; i++) {
        if (s[i] == open) depth++;
        if (s[i] == close && --depth == 0) return i;
    }
    return n;
}

int check_open(const char *s, int b, int i) {
    for (int depth = 0; i >= b; i--) {
        if (s[i] == ')') depth++;
        if (s[i] == '(' && --depth == 0) return i;
    }
    return b;
}

int check_start(const char *s, int b, int i) {
    while (i > b && check_word(s[i - 1])) i--;
    return i;
}

int check_statement(const char *s, int b, int u) {
    for (int i = u - 1, depth = 0; i >= b; i--) {
        if (s[i] == ')') depth++;
        if (s[i] == '(' && depth > 0) depth--;
        if (!depth && (s[i] == ';' || s[i] == '{' || s[i] == '}')) return i + 1;
    }
    return b;
}

bool check_static(const char *s, int b, int at) {
    for (int i = check_statement(s, b, at); i < at; i++)
        if (check_same(s, at, i, "static", 6)) return true;
    return false;
}

bool check_same(const char *s, int n, int i, const char *w, int len) {
    if (i + len > n || memcmp(s + i, w, len) != 0) return false;
    return (i == 0 || !check_word(s[i - 1])) && (i + len == n || !check_word(s[i + len]));
}

bool check_macro(const Findings *f, const char *name, int len) {
    int n = (int)strlen(f->macros);
    for (int i = 0; i < n; i++)
        if (check_same(f->macros, n, i, name, len)) return true;
    return false;
}

bool check_listed(const char *s, int i, int len, const char *const *list) {
    for (; *list; list++)
        if ((int)strlen(*list) == len && memcmp(s + i, *list, len) == 0) return true;
    return false;
}

bool check_field(const char *s, int b, int i) {
    int c = check_back(s, i);
    return c >= b && (s[c] == '.' || (s[c] == '>' && c > b && s[c - 1] == '-'));
}

void check_bodies(const char *s, int n, CheckScan scan, Findings *f) {
    for (int i = 0; i < n; i++) {
        if (s[i] != '{') continue;
        int end = check_match(s, n, i), before = check_back(s, i);
        if (before >= 0 && s[before] == ')') scan(s, i + 1, end, f);
        i = end;
    }
}

void check_add(Findings *f, int at, const char *format, ...) {
    if (f->count >= f->max) return;
    Finding *item = &f->items[f->count++];
    item->at = at;
    va_list args;
    va_start(args, format);
    vsnprintf(item->text, sizeof item->text, format, args);
    va_end(args);
}
