#include <ctype.h>
#include <string.h>
#include "editor.h"
#include "lang.h"
#include "util.h"

static bool has(const Completion *c, const char *w, int n) {
    for (int i = 0; i < c->count; i++)
        if ((int)strlen(c->items[i]) == n && memcmp(c->items[i], w, n) == 0) return true;
    return false;
}

static void offer(Completion *c, const char *prefix, const char *w, int n) {
    if (c->count >= COMPLETE_MAX || n <= c->prefix_len || n >= COMPLETE_WORD) return;
    if (memcmp(w, prefix, c->prefix_len) != 0 || has(c, w, n)) return;
    memcpy(c->items[c->count], w, n);
    c->items[c->count][n] = '\0';
    c->count++;
}

static void offer_list(Completion *c, const char *prefix, const char *const *list) {
    for (; *list; list++) offer(c, prefix, *list, (int)strlen(*list));
}

static void offer_buffer(Completion *c, const Editor *e, const char *prefix) {
    for (int y = 0; y < e->nlines && c->count < COMPLETE_MAX; y++) {
        const Line *l = &e->lines[y];
        int x = 0;
        while (x < l->len) {
            if (!syntax_is_word(l->s[x])) {
                x++;
                continue;
            }
            int start = x;
            while (x < l->len && syntax_is_word(l->s[x])) x++;
            bool at_cursor = y == e->cy && start <= e->cx && e->cx <= x;
            if (!at_cursor && !isdigit((unsigned char)l->s[start])) offer(c, prefix, l->s + start, x - start);
        }
    }
}

void complete_close(Editor *e) {
    e->complete.count = 0;
}

void complete_refresh(Editor *e, const Language *lang) {
    Completion *c = &e->complete;
    const Line *l = &e->lines[e->cy];
    int start = e->cx;
    while (start > 0 && syntax_is_word(l->s[start - 1])) start--;
    c->count = 0;
    c->selected = 0;
    c->prefix_len = e->cx - start;
    if (c->prefix_len < 2 || c->prefix_len >= COMPLETE_WORD || isdigit((unsigned char)l->s[start])) return;

    char prefix[COMPLETE_WORD];
    memcpy(prefix, l->s + start, c->prefix_len);
    prefix[c->prefix_len] = '\0';
    offer_buffer(c, e, prefix);
    if (lang) {
        offer_list(c, prefix, lang->keywords);
        offer_list(c, prefix, lang->types);
        offer_list(c, prefix, lang->constants);
    }
}

bool complete_keys(Editor *e) {
    Completion *c = &e->complete;
    if (!c->count) return false;
    if (key(KEY_DOWN)) {
        c->selected = (c->selected + 1) % c->count;
        return true;
    }
    if (key(KEY_UP)) {
        c->selected = (c->selected + c->count - 1) % c->count;
        return true;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        complete_close(e);
        return true;
    }
    if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        const char *w = c->items[c->selected];
        buffer_type(e, w + c->prefix_len, (int)strlen(w) - c->prefix_len);
        complete_close(e);
        return true;
    }
    return false;
}
