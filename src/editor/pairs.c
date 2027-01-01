#include "editor.h"
#include "lang.h"

static char closer_for(char c) {
    switch (c) {
    case '(': return ')';
    case '[': return ']';
    case '{': return '}';
    case '"': return '"';
    case '\'': return '\'';
    default: return 0;
    }
}

static bool is_closer(char c) {
    return c == ')' || c == ']' || c == '}';
}

static bool is_quote(char c) {
    return c == '"' || c == '\'';
}

static char at(const Editor *e, int x) {
    const Line *l = &e->lines[e->cy];
    return x >= 0 && x < l->len ? l->s[x] : 0;
}

static bool only_spaces_before(const Editor *e) {
    return line_indent(&e->lines[e->cy]) >= e->cx;
}

void pairs_type(Editor *e, char c) {
    char prev = at(e, e->cx - 1), next = at(e, e->cx);
    if (prev == '\\') {
        buffer_type(e, &c, 1);
        return;
    }
    if ((is_closer(c) || is_quote(c)) && next == c) {
        e->cx++;
        return;
    }
    if (is_closer(c) && e->cx >= TAB_WIDTH && only_spaces_before(e)) buffer_backspace(e);

    char close = closer_for(c);
    if (is_quote(c) && syntax_is_word(prev)) close = 0;
    bool room = !next || next == ' ' || next == ',' || next == ';' || is_closer(next);
    if (close && room) {
        char pair[2] = {c, close};
        buffer_type(e, pair, 2);
        e->cx--;
        return;
    }
    buffer_type(e, &c, 1);
}

bool pairs_backspace(Editor *e) {
    char prev = at(e, e->cx - 1), next = at(e, e->cx);
    if (!prev || closer_for(prev) != next) return false;
    buffer_delete(e);
    buffer_backspace(e);
    return true;
}

void pairs_newline(Editor *e) {
    char prev = at(e, e->cx - 1), next = at(e, e->cx);
    bool opens = prev == '{' || prev == '(' || prev == '[';
    bool split = opens && closer_for(prev) == next;
    buffer_newline(e);
    if (!opens) return;
    if (split) {
        buffer_newline(e);
        e->cy--;
        e->cx = e->lines[e->cy].len;
    }
    buffer_type(e, "    ", TAB_WIDTH);
}

static bool match_from(const Editor *e, int x, int *x1, int *y1) {
    char c = at(e, x), other = 0;
    int dir = is_closer(c) ? -1 : 1, depth = 0;
    if (!c || is_quote(c)) return false;
    if (dir > 0) other = closer_for(c);
    else other = c == ')' ? '(' : c == ']' ? '[' : '{';
    if (!other) return false;
    for (int y = e->cy; y >= 0 && y < e->nlines; y += dir) {
        const Line *l = &e->lines[y];
        if (y != e->cy) x = dir > 0 ? 0 : l->len - 1;
        for (; x >= 0 && x < l->len; x += dir) {
            if (l->s[x] == c) depth++;
            else if (l->s[x] == other && --depth == 0) {
                *x1 = x;
                *y1 = y;
                return true;
            }
        }
    }
    return false;
}

bool pairs_match(const Editor *e, int *x0, int *x1, int *y1) {
    for (*x0 = e->cx; *x0 >= e->cx - 1; --*x0)
        if (match_from(e, *x0, x1, y1)) return true;
    return false;
}
