#include "vi_private.h"

static Pos next_word(const Editor *e, Pos p, bool big) {
    int kind = class_at(e, p.x, p.y, big);
    while (kind && class_at(e, p.x, p.y, big) == kind) p.x++;
    for (;;) {
        while (p.x < len(e, p.y) && !class_at(e, p.x, p.y, big)) p.x++;
        if (p.x < len(e, p.y) || p.y == e->nlines - 1) return p;
        p = (Pos){0, p.y + 1};
        if (len(e, p.y) == 0) return p;
    }
}

static Pos back_word(const Editor *e, Pos p, bool big) {
    do {
        if (p.x == 0) {
            if (p.y == 0) return p;
            p.y--;
            p.x = len(e, p.y);
            if (p.x == 0) return p;
        }
        p.x--;
    } while (!class_at(e, p.x, p.y, big));
    int kind = class_at(e, p.x, p.y, big);
    while (p.x > 0 && class_at(e, p.x - 1, p.y, big) == kind) p.x--;
    return p;
}

Pos vi_end_word(const Editor *e, Pos p, bool big) {
    p.x++;
    while (!class_at(e, p.x, p.y, big)) {
        if (++p.x < len(e, p.y)) continue;
        if (p.y == e->nlines - 1) return (Pos){len(e, p.y) ? len(e, p.y) - 1 : 0, p.y};
        p = (Pos){0, p.y + 1};
    }
    int kind = class_at(e, p.x, p.y, big);
    while (class_at(e, p.x + 1, p.y, big) == kind) p.x++;
    return p;
}

static Pos paragraph(const Editor *e, Pos p, int dir) {
    int y = p.y, last = e->nlines - 1;
    while (y + dir >= 0 && y + dir <= last && len(e, y) == 0) y += dir;
    while (y + dir >= 0 && y + dir <= last && len(e, y) > 0) y += dir;
    return (Pos){dir > 0 && y == last ? len(e, y) : 0, y};
}

bool vi_seek(const Editor *e, char kind, char c, int n, bool again, Pos *p) {
    int dir = kind == 'f' || kind == 't' ? 1 : -1;
    bool till = kind == 't' || kind == 'T';
    int x = p->x + (again && till ? dir : 0);
    while (n--) {
        do x += dir;
        while (x >= 0 && x < len(e, p->y) && e->lines[p->y].s[x] != c);
        if (x < 0 || x >= len(e, p->y)) return false;
    }
    p->x = till ? x - dir : x;
    return true;
}

static bool match_bracket(Editor *e, Pos *p) {
    int x = p->x, x0, x1, y1;
    while (x < len(e, p->y) && !strchr("()[]{}", e->lines[p->y].s[x])) x++;
    if (x >= len(e, p->y)) return false;
    e->cx = x;
    bool found = pairs_match(e, &x0, &x1, &y1);
    e->cx = p->x;
    if (found) *p = (Pos){x1, y1};
    return found;
}

static bool search(App *a, bool forward, Pos *p) {
    Editor *e = app_doc(a);
    Editor before = *e;
    if (!a->find[0] || !find_from(a, e->cx + (forward ? 1 : -1), e->cy, forward)) {
        app_say(a, "Not found: %s", a->find);
        return false;
    }
    *p = (Pos){e->ax, e->ay};
    e->cx = before.cx;
    e->cy = before.cy;
    e->ax = before.ax;
    e->ay = before.ay;
    e->selecting = before.selecting;
    a->message[0] = '\0';
    return true;
}

static bool word_under_cursor(App *a) {
    const Editor *e = app_doc(a);
    int x0 = e->cx, x1;
    if (class_at(e, x0, e->cy, false) != 1) return false;
    while (x0 > 0 && class_at(e, x0 - 1, e->cy, false) == 1) x0--;
    for (x1 = x0; class_at(e, x1, e->cy, false) == 1;) x1++;
    snprintf(a->find, sizeof a->find, "%.*s", x1 - x0, e->lines[e->cy].s + x0);
    return true;
}

bool vi_motion(App *a, char c, int n, bool counted, Span *span) {
    Editor *e = app_doc(a);
    Pos *p = &span->to;
    int last = e->nlines - 1;
    switch (c) {
    case 'h': case '\b': p->x = p->x > n ? p->x - n : 0; return true;
    case 'l': case ' ': p->x = clamp(p->x + n, 0, len(e, p->y)); return true;
    case 'j': case '\n': p->y = clamp(p->y + n, 0, last); span->lines = true; return true;
    case 'k': p->y = clamp(p->y - n, 0, last); span->lines = true; return true;
    case '0': p->x = 0; return true;
    case '^': p->x = line_indent(&e->lines[p->y]); return true;
    case '$':
        p->y = clamp(p->y + n - 1, 0, last);
        p->x = len(e, p->y);
        return true;
    case 'w': case 'W': while (n--) *p = next_word(e, *p, c == 'W'); return true;
    case 'b': case 'B': while (n--) *p = back_word(e, *p, c == 'B'); return true;
    case 'e': case 'E':
        while (n--) *p = vi_end_word(e, *p, c == 'E');
        span->inclusive = true;
        return true;
    case '{': case '}': while (n--) *p = paragraph(e, *p, c == '}' ? 1 : -1); return true;
    case 'G':
        p->y = counted ? clamp(n - 1, 0, last) : last;
        p->x = line_indent(&e->lines[p->y]);
        span->lines = true;
        return true;
    case '%': span->inclusive = true; return match_bracket(e, p);
    case 'n': case 'N': return search(a, c == 'n', p);
    case '*': return word_under_cursor(a) && search(a, true, p);
    case ';': case ',': {
        char kind = vs.seek_kind;
        if (!kind) return false;
        if (c == ',') kind = isupper((unsigned char)kind) ? (char)tolower(kind) : (char)toupper(kind);
        span->inclusive = kind == 'f' || kind == 't';
        return vi_seek(e, kind, vs.seek_char, n, true, p);
    }
    }
    return false;
}

static bool quote_object(const Editor *e, char q, bool around, Span *s) {
    const Line *l = &e->lines[e->cy];
    int open = -1;
    for (int x = 0; x < l->len; x++) {
        if (l->s[x] == '\\') {
            x++;
        } else if (l->s[x] == q && open < 0) {
            open = x;
        } else if (l->s[x] == q) {
            if (x >= e->cx) {
                s->from = (Pos){open + !around, e->cy};
                s->to = (Pos){x + around, e->cy};
                return true;
            }
            open = -1;
        }
    }
    return false;
}

static bool bracket_object(const Editor *e, char open, char close, bool around, Span *s) {
    Pos from = {e->cx, e->cy}, to;
    int depth = 0;
    bool on_close = from.x < len(e, from.y) && e->lines[from.y].s[from.x] == close;
    if (on_close) from.x--;
    for (;; from.x--) {
        while (from.x < 0) {
            if (--from.y < 0) return false;
            from.x = len(e, from.y) - 1;
        }
        char c = from.x < len(e, from.y) ? e->lines[from.y].s[from.x] : 0;
        if (c == close) depth++;
        if (c == open && depth-- == 0) break;
    }
    depth = 0;
    for (to = from;; to.x++) {
        while (to.x >= len(e, to.y)) {
            if (++to.y == e->nlines) return false;
            to.x = 0;
        }
        char c = e->lines[to.y].s[to.x];
        if (c == open) depth++;
        if (c == close && --depth == 0) break;
    }
    bool block = !around && from.x == len(e, from.y) - 1 && line_indent(&e->lines[to.y]) == to.x;
    if (block && to.y - from.y > 1) {
        s->from = (Pos){0, from.y + 1};
        s->to = (Pos){0, to.y - 1};
        s->lines = true;
        return true;
    }
    s->from = (Pos){from.x + !around, from.y};
    s->to = (Pos){to.x + around, to.y};
    return true;
}

static bool blank(const Editor *e, int y) {
    return line_indent(&e->lines[y]) == len(e, y);
}

static bool paragraph_object(const Editor *e, bool around, Span *s) {
    int y0 = e->cy, y1 = e->cy;
    bool empty = blank(e, y0);
    while (y0 > 0 && blank(e, y0 - 1) == empty) y0--;
    while (y1 < e->nlines - 1 && blank(e, y1 + 1) == empty) y1++;
    if (around) {
        int y2 = y1;
        while (y2 < e->nlines - 1 && blank(e, y2 + 1) != empty) y2++;
        if (y2 > y1) y1 = y2;
        else while (y0 > 0 && blank(e, y0 - 1) != empty) y0--;
    }
    s->from = (Pos){0, y0};
    s->to = (Pos){0, y1};
    s->lines = true;
    return true;
}

bool vi_object(const Editor *e, char c, bool around, Span *s) {
    int y = e->cy, x0 = e->cx, x1 = e->cx;
    switch (c) {
    case 'w': case 'W': {
        int kind = class_at(e, x0, y, c == 'W');
        while (x0 > 0 && class_at(e, x0 - 1, y, c == 'W') == kind) x0--;
        while (x1 < len(e, y) && class_at(e, x1, y, c == 'W') == kind) x1++;
        while (around && x1 < len(e, y) && !class_at(e, x1, y, false)) x1++;
        s->from = (Pos){x0, y};
        s->to = (Pos){x1, y};
        return true;
    }
    case '"': case '\'': case '`': return quote_object(e, c, around, s);
    case '(': case ')': case 'b': return bracket_object(e, '(', ')', around, s);
    case '{': case '}': case 'B': return bracket_object(e, '{', '}', around, s);
    case '[': case ']': return bracket_object(e, '[', ']', around, s);
    case '<': case '>': return bracket_object(e, '<', '>', around, s);
    case 'p': return paragraph_object(e, around, s);
    }
    return false;
}
