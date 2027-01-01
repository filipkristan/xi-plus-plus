#include <stdlib.h>
#include "input_private.h"

#define MULTI_SECONDS 0.4

typedef struct {
    int x0, y0, x1, y1;
} Span;

static int unit = 1;
static Span anchor;

static int kind(char c) {
    return syntax_is_word(c) ? 1 : c == ' ' || c == '\t' ? 2 : 3;
}

static Span word_at(const Editor *e, int x, int y) {
    const Line *l = &e->lines[y];
    if (!l->len) return (Span){0, y, 0, y};
    if (x >= l->len || (x > 0 && kind(l->s[x]) != 1 && kind(l->s[x - 1]) == 1)) x = x > 0 ? x - 1 : 0;
    int k = kind(l->s[x]), x0 = x, x1 = x + 1;
    while (x0 > 0 && kind(l->s[x0 - 1]) == k) x0--;
    while (x1 < l->len && kind(l->s[x1]) == k) x1++;
    return (Span){x0, y, x1, y};
}

static Span line_at(const Editor *e, int y) {
    if (y < e->nlines - 1) return (Span){0, y, 0, y + 1};
    return (Span){0, y, e->lines[y].len, y};
}

static Span unit_at(const Editor *e) {
    return unit == 2 ? word_at(e, e->cx, e->cy) : line_at(e, e->cy);
}

static bool before(int x, int y, int bx, int by) {
    return y < by || (y == by && x < bx);
}

static void cover(Editor *e, Span s) {
    e->selecting = true;
    if (before(s.x0, s.y0, anchor.x0, anchor.y0)) {
        e->ax = anchor.x1, e->ay = anchor.y1;
        e->cx = s.x0, e->cy = s.y0;
    } else {
        e->ax = anchor.x0, e->ay = anchor.y0;
        e->cx = s.x1, e->cy = s.y1;
    }
}

void clicks_press(Editor *e, bool shift) {
    static double last;
    static int lx, ly;
    double now = GetTime();
    bool again = !shift && now - last < MULTI_SECONDS && ly == e->cy && abs(lx - e->cx) <= 1;
    unit = again ? unit % 3 + 1 : 1;
    last = now;
    lx = e->cx;
    ly = e->cy;
    if (unit == 1) return;
    anchor = unit_at(e);
    cover(e, anchor);
}

void clicks_drag(Editor *e) {
    if (unit > 1) cover(e, unit_at(e));
}
