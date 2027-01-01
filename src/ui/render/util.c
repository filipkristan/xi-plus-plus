#include "render_private.h"

void ui_text(Font font, const char *s, float x, float ui_middle, Color color) {
    DrawTextEx(font, s, (Vector2){(int)x, (int)(ui_middle - font.baseSize / 2.0f)}, font.baseSize, 0, color);
}

void ui_text_right(const View *v, const char *s, float right, float ui_middle, Color color) {
    ui_text(v->ui, s, right - strlen(s) * v->ui_cw, ui_middle, color);
}

float ui_middle(Rectangle r) {
    return r.y + r.height / 2;
}

void ui_rounded(Rectangle r, float radius, Color color) {
    float side = r.width < r.height ? r.width : r.height;
    DrawRectangleRounded(r, 2 * radius / side, 8, color);
}

void ui_bordered(Rectangle r, float radius, Color fill, Color edge) {
    ui_rounded(r, radius, edge);
    ui_rounded((Rectangle){r.x + 1, r.y + 1, r.width - 2, r.height - 2}, radius - 1, fill);
}

void ui_rule(float x, float y, float w, float h) {
    DrawRectangle((int)x, (int)y, (int)w, (int)h, theme->edge);
}

void ui_outline(Rectangle r, Color color) {
    int x = (int)r.x, y = (int)r.y, w = (int)r.width, h = (int)r.height;
    DrawRectangle(x, y, w, 2, color);
    DrawRectangle(x, y + h - 2, w, 2, color);
    DrawRectangle(x, y, 2, h, color);
    DrawRectangle(x + w - 2, y, 2, h, color);
}

void ui_ring(Rectangle r) {
    ui_outline(r, theme->accent);
}

void ui_selection(const App *a, const View *v, float x, float mid) {
    int lo = a->input_mark < a->input_cursor ? a->input_mark : a->input_cursor;
    int hi = a->input_mark > a->input_cursor ? a->input_mark : a->input_cursor;
    if (hi > lo) DrawRectangle((int)(x + lo * v->ui_cw), (int)mid - 10, (int)((hi - lo) * v->ui_cw), 20, theme->select);
}

void ui_caret(const App *a, const View *v, float x, float mid) {
    DrawRectangle((int)(x + a->input_cursor * v->ui_cw), (int)mid - 9, 2, 18, theme->accent);
}

void ui_underline(const View *v, const char *s, char hot, float x, float ui_middle) {
    int i = 0;
    while (s[i] && tolower((unsigned char)s[i]) != hot) i++;
    if (s[i]) DrawRectangle((int)(x + i * v->ui_cw), (int)ui_middle + 8, (int)v->ui_cw, 1, theme->accent);
}

void ui_clip(Rectangle r) {
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
}

bool ui_hovers(const App *a, Rectangle r) {
    return !a->menu && !a->about && CheckCollisionPointRec(GetMousePosition(), r);
}

Rectangle ui_focus_rect(Rectangle r) {
    return (Rectangle){r.x - 3, r.y - 3, r.width + 6, r.height + 6};
}

Color ui_problem_color(int kind) {
    return kind == PROBLEM_ERROR ? theme->red : theme->yellow;
}

Color ui_mode_color(const App *a) {
    if (a->vi_mode == VI_INSERT) return theme->green;
    return a->vi_mode == VI_NORMAL ? theme->accent : theme->yellow;
}
