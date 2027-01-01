#include "render_private.h"

static unsigned char *kinds;
static int kinds_cap;

void draw_text_free(void) {
    free(kinds);
    kinds = NULL;
    kinds_cap = 0;
}

static void reserve_kinds(const Editor *e) {
    for (int i = 0; i < e->nlines; i++) {
        if (kinds_cap >= e->lines[i].len) continue;
        kinds_cap = e->lines[i].len * 2;
        kinds = realloc(kinds, kinds_cap);
    }
}

static Vector2 cell(const Editor *e, const View *v, int x, int y) {
    return (Vector2){v->text.x + v->gutter + (x - e->left) * v->cw, v->text.y + (y - e->top) * v->lh};
}

static void draw_selection(const Editor *e, const View *v, int i) {
    if (!selection_active(e)) return;
    int x0, y0, x1, y1;
    selection_range(e, &x0, &y0, &x1, &y1);
    if (i < y0 || i > y1) return;
    int from = i == y0 ? x0 : 0, to = i == y1 && e->visual != VISUAL_LINES ? x1 : e->lines[i].len + 1;
    if (from < e->left) from = e->left;
    if (to <= from) return;
    Vector2 p = cell(e, v, from, i);
    DrawRectangle((int)p.x, (int)p.y, (int)((to - from) * v->cw), (int)v->lh, theme->select);
}

static void draw_line(const App *a, const View *v, int i, bool syntax) {
    const Editor *e = app_doc(a);
    float y = cell(e, v, 0, i).y, mid = y + v->lh / 2;
    if (i == e->cy) DrawRectangle((int)v->text.x, (int)y, (int)v->text.width, (int)v->lh, theme->line);
    draw_selection(e, v, i);

    int problem = problems_at(a, e->real, i);
    Color color = problem ? ui_problem_color(problem) : i == e->cy ? theme->ink : theme->faint;
    if (problem) DrawCircleV((Vector2){v->text.x + 11, mid}, 4, color);
    char num[16];
    snprintf(num, sizeof num, "%5d", i + 1);
    ui_text(v->code, num, v->text.x + 18, mid, color);

    const Line *l = &e->lines[i];
    for (int c = e->left; c < l->len && c - e->left <= v->cols; c++) {
        if (l->s[c] == ' ') continue;
        Vector2 p = {cell(e, v, c, i).x, y + 2};
        DrawTextCodepoint(v->code, (unsigned char)l->s[c], p, v->code.baseSize, theme->syntax[syntax ? kinds[c] : H_TEXT]);
    }
}

static void draw_bracket(const Editor *e, const View *v, int x, int y) {
    if (x < e->left || y < e->top || y >= e->top + v->rows) return;
    Vector2 p = cell(e, v, x, y);
    DrawRectangle((int)p.x, (int)(p.y + v->lh) - 3, (int)v->cw, 2, theme->accent);
}

static void draw_brackets(const Editor *e, const View *v) {
    int x0, x1, y1;
    if (!pairs_match(e, &x0, &x1, &y1)) return;
    draw_bracket(e, v, x0, e->cy);
    draw_bracket(e, v, x1, y1);
}

void draw_text(const App *a, const View *v) {
    const Editor *e = app_doc(a);
    const Language *lang = lang_for_path(e->path);
    int depth = 0;
    reserve_kinds(e);
    for (int i = 0; lang && i < e->top; i++) syntax_highlight(lang, &e->lines[i], &depth, kinds);

    DrawRectangleRec(v->text, theme->edit);
    ui_clip(v->text);
    for (int i = e->top; i < e->top + v->rows && i < e->nlines; i++) {
        if (lang) syntax_highlight(lang, &e->lines[i], &depth, kinds);
        draw_line(a, v, i, lang != NULL);
    }
    draw_brackets(e, v);
    if (e->cy >= e->top && e->cy < e->top + v->rows && e->cx >= e->left) {
        Vector2 p = cell(e, v, e->cx, e->cy);
        bool block = a->vi && a->vi_mode != VI_INSERT;
        DrawRectangle((int)p.x, (int)p.y + 2, block ? (int)v->cw : 2, (int)v->lh - 4, block ? ui_mode_color(a) : theme->accent);
        if (block && e->cx < e->lines[e->cy].len)
            DrawTextCodepoint(v->code, (unsigned char)e->lines[e->cy].s[e->cx], (Vector2){p.x, p.y + 2}, v->code.baseSize, theme->on_accent);
    }
    if (e->nlines > v->rows) ui_rounded(view_scrollbar(e, v), 2.5f, theme->edge);
    EndScissorMode();
}

void draw_completion(const App *a, const View *v) {
    const Editor *e = app_doc(a);
    const Completion *c = &e->complete;
    if (!c->count || e->cy < e->top || e->cy >= e->top + v->rows) return;
    int widest = 0;
    for (int i = 0; i < c->count; i++) {
        int n = (int)strlen(c->items[i]);
        if (n > widest) widest = n;
    }
    float w = widest * v->cw + 24, h = c->count * v->lh + 8;
    Vector2 p = cell(e, v, e->cx - c->prefix_len, e->cy);
    float x = p.x - 12, y = p.y + v->lh + 2;
    if (y + h > v->text.y + v->text.height) y = p.y - h - 2;
    if (x + w > v->width) x = v->width - w;
    ui_bordered((Rectangle){x, y, w, h}, RADIUS, theme->popup, theme->edge);
    for (int i = 0; i < c->count; i++) {
        Rectangle row = {x + 4, y + 4 + i * v->lh, w - 8, v->lh};
        if (i == c->selected) ui_rounded(row, 4, theme->select);
        ui_text(v->code, c->items[i], x + 12, ui_middle(row), theme->ink);
    }
}
