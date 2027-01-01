#include <ctype.h>
#include <string.h>
#include "find.h"
#include "editor.h"

static bool matches(const char *s, const char *query, int n, bool exact) {
    for (int i = 0; i < n; i++) {
        char c = exact ? s[i] : (char)tolower((unsigned char)s[i]);
        if (c != query[i]) return false;
    }
    return true;
}

static int find_in_line(const Line *l, const char *query, int n, bool exact, int from, bool forward) {
    int last = l->len - n;
    int step = forward ? 1 : -1;
    if (!forward && from > last) from = last;
    for (int x = from; x >= 0 && x <= last; x += step)
        if (matches(l->s + x, query, n, exact)) return x;
    return -1;
}

bool find_from(App *a, int x, int y, bool forward) {
    Editor *e = app_doc(a);
    int n = (int)strlen(a->find);
    if (!n) return false;
    bool exact = false;
    for (int i = 0; i < n; i++)
        if (isupper((unsigned char)a->find[i])) exact = true;

    for (int i = 0; i <= e->nlines; i++) {
        const Line *l = &e->lines[y];
        int from = i == 0 ? x : forward ? 0 : l->len;
        int at = find_in_line(l, a->find, n, exact, from, forward);
        if (at >= 0) {
            e->selecting = true;
            e->ax = at;
            e->ay = e->cy = y;
            e->cx = e->want_cx = at + n;
            return true;
        }
        y = (y + (forward ? 1 : e->nlines - 1)) % e->nlines;
    }
    return false;
}

void find_step(App *a, bool forward) {
    const Editor *e = app_doc(a);
    int x0 = e->cx, y0 = e->cy, x1 = e->cx, y1 = e->cy;
    if (selection_active(e)) selection_range(e, &x0, &y0, &x1, &y1);
    bool found = forward ? find_from(a, x1, y1, true) : find_from(a, x0 - 1, y0, false);
    if (found) a->message[0] = '\0';
    else app_say(a, "Not found: %s", a->find);
}
