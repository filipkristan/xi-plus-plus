#include "render_private.h"
#include "util.h"

static void draw_errors(const App *a, const View *v) {
    if (!a->nproblems) ui_text(v->ui, "No problems", v->panel.x + 18, v->panel.y + PANEL_HEADER + 13, theme->dim);
    for (int i = a->panel_top; i < a->nproblems; i++) {
        const Problem *p = &a->problems[i];
        Rectangle r = view_problem(a, v, i);
        if (r.y > v->panel.y + v->panel.height) break;
        char where[600];
        snprintf(where, sizeof where, "%s:%d", path_base(p->path), p->line);
        if (i == a->problem) ui_rounded(r, RADIUS, theme->select);
        else if (ui_hovers(a, r)) ui_rounded(r, RADIUS, theme->hover);
        DrawCircleV((Vector2){r.x + 16, ui_middle(r)}, 4, ui_problem_color(p->kind));
        int room = (int)((r.width - 60) / v->ui_cw) - (int)strlen(where);
        char message[256];
        snprintf(message, sizeof message, "%.*s", room > 0 ? room : 0, p->text);
        ui_text(v->ui, message, r.x + 32, ui_middle(r), theme->ink);
        ui_text_right(v, where, r.x + r.width - 14, ui_middle(r), theme->dim);
    }
}

static void draw_output(const App *a, const View *v) {
    int rows = view_panel_rows(a, v), end = a->output_len;
    if (!end) {
        ui_text(v->ui, "Nothing has run yet", v->panel.x + 18, v->panel.y + PANEL_HEADER + 11, theme->dim);
        return;
    }
    if (a->output[end - 1] == '\n') end--;
    for (int skip = a->panel_top; skip > 0 && end > 0; skip--)
        while (end > 0 && a->output[--end] != '\n') {}
    int start = end, count = 0;
    while (start > 0 && count < rows)
        if (a->output[start - 1] != '\n' || ++count < rows) start--;
        else break;
    int fit = (int)((v->panel.width - 36) / v->output_cw);
    for (int row = 0; start <= end && row < rows; row++) {
        int n = 0;
        while (start + n < end && a->output[start + n] != '\n') n++;
        char line[1024];
        snprintf(line, sizeof line, "%.*s", n < fit ? n : fit, a->output + start);
        ui_text(v->output, line, v->panel.x + 18, v->panel.y + PANEL_HEADER + v->output_lh / 2 + row * v->output_lh, theme->ink);
        start += n + 1;
    }
}

static void draw_terminal(const App *a, const View *v) {
    int rows = view_panel_rows(a, v), count = term_count(), end = count - a->panel_top, n;
    int start = end - rows > 0 ? end - rows : 0, fit = (int)((v->panel.width - 36) / v->output_cw);
    float x = v->panel.x + 18, y = v->panel.y + PANEL_HEADER + v->output_lh / 2;
    for (int i = start; i < end; i++) {
        const char *s = term_line(i, &n);
        char line[TERM_COLS + 1];
        snprintf(line, sizeof line, "%.*s", n < fit ? n : fit, s);
        ui_text(v->output, line, x, y + (i - start) * v->output_lh, theme->ink);
    }
    if (end != count || !term_running()) return;
    Rectangle caret = {x + term_column() * v->output_cw, y + (end - 1 - start) * v->output_lh - v->output_lh / 2 + 2,
                       v->output_cw, v->output_lh - 4};
    if (a->typing) DrawRectangleRec(caret, theme->accent);
    else ui_outline(caret, theme->dim);
}

void draw_panel(const App *a, const View *v) {
    if (!a->show_panel) return;
    DrawRectangleRec(v->panel, theme->face);
    ui_rule(v->panel.x, v->panel.y, v->panel.width, 1);
    for (int i = 0; i < PANEL_COUNT; i++) {
        Rectangle r = view_panel_tab(v, i);
        bool active = a->panel == i;
        ui_text(active ? v->bold : v->ui, PANEL_NAMES[i], r.x, ui_middle(r), active || ui_hovers(a, r) ? theme->ink : theme->dim);
        if (active) DrawRectangle((int)r.x, (int)(r.y + r.height) - 2, (int)r.width, 2, theme->accent);
        if (a->focus == FOCUS_PANEL && a->focus_item == i) ui_ring((Rectangle){r.x - 8, r.y, r.width + 16, r.height});
    }
    Rectangle close = view_panel_close(v);
    if (ui_hovers(a, close)) ui_rounded(close, 4, theme->hover);
    if (a->focus == FOCUS_PANEL && a->focus_item == PANEL_COUNT) ui_ring(close);
    icon_cross(close.x + close.width / 2, ui_middle(close), 4, theme->dim);

    ui_clip((Rectangle){v->panel.x, v->panel.y + PANEL_HEADER, v->panel.width, v->panel.height - PANEL_HEADER});
    if (a->panel == PANEL_ERRORS) draw_errors(a, v);
    else if (a->panel == PANEL_OUTPUT) draw_output(a, v);
    else draw_terminal(a, v);
    EndScissorMode();
}

void draw_status(const App *a, const View *v) {
    const Editor *e = app_doc(a);
    const Language *lang = lang_for_path(e->path);
    float mid = ui_middle(v->status), x = 18;
    DrawRectangleRec(v->status, theme->face);
    ui_rule(0, v->status.y, v->width, 1);
    if (a->prompt != PROMPT_NONE && a->prompt != PROMPT_FIND) {
        char prompt[4096];
        int start = prompt_text(a, v->inline_at >= 0 || v->rename_at >= 0, prompt, sizeof prompt);
        float at = x + start * v->ui_cw;
        DrawRectangle(0, (int)v->status.y, 3, (int)v->status.height, theme->accent);
        if (start >= 0) ui_selection(a, v, at, mid);
        ui_text(v->ui, prompt, x, mid, theme->ink);
        if (start >= 0) ui_caret(a, v, at, mid);
        return;
    }
    char where[64];
    const char *name = lang ? lang->name : "Text";
    snprintf(where, sizeof where, "Ln %d, Col %d", e->cy + 1, e->cx + 1);
    float right = v->width - 18, left = right - (strlen(name) + strlen(where) + 3) * v->ui_cw;
    ui_text_right(v, name, right, mid, lang ? theme->accent : theme->dim);
    ui_text(v->ui, where, left, mid, theme->dim);

    if (a->vi) {
        const char *mode = vi_mode_name(a);
        Rectangle badge = {8, v->status.y + 4, strlen(mode) * v->ui_cw + 16, v->status.height - 7};
        ui_rounded(badge, 4, ui_mode_color(a));
        ui_text(v->bold, mode, badge.x + 8, mid, theme->on_accent);
        ui_text(v->ui, a->vi_pending, badge.x + badge.width + 8, mid, theme->ink);
        x = badge.x + badge.width + 14 + strlen(a->vi_pending) * v->ui_cw;
    }
    ui_clip((Rectangle){0, v->status.y, left - 12, v->status.height});
    if (a->message[0] && a->build != BUILD_NONE) {
        DrawCircleV((Vector2){x + 4, mid}, 4, a->build == BUILD_FAILED ? theme->red : theme->green);
        x += 18;
    }
    ui_text(v->ui, a->message, x, mid, theme->dim);
    EndScissorMode();
}

void draw_quick(const App *a, const View *v) {
    int n = quick_count();
    if (a->prompt != PROMPT_OPEN || !n) return;
    ui_bordered(view_quick(v, n), 8, theme->popup, theme->edge);
    for (int i = 0; i < n; i++) {
        Rectangle r = view_quick_row(v, n, i);
        const char *path = quick_result(i), *name = path_base(path);
        if (i == a->quick_item) ui_rounded(r, 4, theme->select);
        else if (CheckCollisionPointRec(GetMousePosition(), r)) ui_rounded(r, 4, theme->hover);
        ui_text(v->ui, name, r.x + 12, ui_middle(r), theme->ink);
        if (name != path) {
            char dir[512];
            snprintf(dir, sizeof dir, "%.*s", (int)(name - path - 1), path);
            ui_text(v->ui, dir, r.x + 28 + strlen(name) * v->ui_cw, ui_middle(r), theme->dim);
        }
    }
}
