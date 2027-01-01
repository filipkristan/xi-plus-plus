#include "input_private.h"
#include "menu.h"

static void place_cursor(Editor *e, const View *v, Vector2 m) {
    int row = m.y < v->text.y ? -1 : (int)((m.y - v->text.y) / v->lh);
    e->cy = clamp(e->top + row, 0, e->nlines - 1);
    int col = e->left + (int)((m.x - v->text.x - v->gutter) / v->cw + 0.5f);
    e->cx = clamp(col, 0, e->lines[e->cy].len);
}

static void drag_scrollbar(Editor *e, const View *v, float y) {
    float h = view_scrollbar(e, v).height, room = v->text.height - 8 - h;
    if (room > 0) e->top = clamp((int)((y - v->text.y - h / 2) / room * (e->nlines - 1)), 0, e->nlines - 1);
}

void input_point(Editor *e, const View *v, Vector2 m) {
    if (selection_active(e)) {
        int x0, y0, x1, y1, cx = e->cx, cy = e->cy;
        selection_range(e, &x0, &y0, &x1, &y1);
        place_cursor(e, v, m);
        bool inside = (e->cy > y0 || (e->cy == y0 && e->cx >= x0)) && (e->cy < y1 || (e->cy == y1 && e->cx <= x1));
        e->cx = cx, e->cy = cy;
        if (inside) return;
    }
    selection_clear(e);
    place_cursor(e, v, m);
    e->want_cx = e->cx;
}

void input_mouse(Editor *e, const View *v, bool shift) {
    static int dragging, scrolling;
    Vector2 m = GetMousePosition();
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, v->text);
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && dragging == e->id && !selection_active(e)) selection_clear(e);
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) dragging = scrolling = 0;
    if (click && e->nlines > v->rows && m.x >= v->text.x + v->text.width - 14) {
        scrolling = e->id;
    } else if (click) {
        if (!shift) selection_clear(e);
        selection_anchor(e, e->cx, e->cy);
        place_cursor(e, v, m);
        if (!shift) e->ax = e->cx, e->ay = e->cy;
        clicks_press(e, shift);
        dragging = e->id;
    } else if (dragging == e->id) {
        place_cursor(e, v, m);
        clicks_drag(e);
    }
    if (scrolling == e->id) drag_scrollbar(e, v, m.y);
}

static int output_lines(const App *a) {
    int n = 0;
    for (int i = 0; i < a->output_len; i++) n += a->output[i] == '\n';
    return n;
}

static int panel_most(const App *a, const View *v) {
    int lines = a->panel == PANEL_ERRORS ? a->nproblems : a->panel == PANEL_OUTPUT ? output_lines(a) : term_count();
    int most = lines - view_panel_rows(a, v);
    return most > 0 ? most : 0;
}

void input_wheel(App *a, const View *v) {
    int by = (int)(GetMouseWheelMove() * 3);
    Vector2 m = GetMousePosition();
    Editor *e = app_doc(a);
    if (!by) return;
    if (a->show_files && CheckCollisionPointRec(m, v->files)) {
        a->files_top -= by;
    } else if (a->show_panel && CheckCollisionPointRec(m, v->panel)) {
        a->panel_top = clamp(a->panel_top + (a->panel == PANEL_ERRORS ? -by : by), 0, panel_most(a, v));
    } else {
        e->top = clamp(e->top - by, 0, e->nlines - 1);
    }
}

static void click_panel(App *a, const View *v, Vector2 m) {
    if (CheckCollisionPointRec(m, view_panel_close(v))) a->show_panel = false;
    for (int i = 0; i < PANEL_COUNT; i++)
        if (CheckCollisionPointRec(m, view_panel_tab(v, i))) input_show_panel(a, i);
    if (m.y < v->panel.y + PANEL_HEADER) return;
    if (a->panel == PANEL_TERMINAL) a->typing = true;
    if (a->panel != PANEL_ERRORS) return;
    for (int i = a->panel_top; i < a->nproblems; i++) {
        if (!CheckCollisionPointRec(m, view_problem(a, v, i))) continue;
        problems_goto(a, i);
        return;
    }
}

static void click_tabs(App *a, const View *v, Vector2 m) {
    for (int i = 0; i < a->ndocs; i++) {
        if (!CheckCollisionPointRec(m, view_tab(a, v, i))) continue;
        if (CheckCollisionPointRec(m, view_tab_close(a, v, i))) docs_close(a, i);
        else a->active = i;
        return;
    }
}

bool input_resize_panel(App *a, const View *v) {
    static bool resizing;
    Vector2 m = GetMousePosition();
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) resizing = false;
    if (a->show_panel && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, view_panel_edge(v)))
        resizing = true;
    if (resizing) a->panel_height = (int)(v->status.y - m.y);
    return resizing;
}

int input_click_chrome(App *a, const View *v) {
    Vector2 m = GetMousePosition();
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || CheckCollisionPointRec(m, v->text)) return CMD_NONE;
    for (int i = 0; i < TOOL_COUNT; i++)
        if (CheckCollisionPointRec(m, view_tool(i))) return view_tool_enabled(a, i) ? TOOLS[i].cmd : CMD_BUSY;
    if (CheckCollisionPointRec(m, v->find)) return CMD_FIND;
    if (a->show_files && CheckCollisionPointRec(m, view_create(v))) {
        Rectangle r = view_create(v);
        menu_popup(a, POPUP_ADD, (Vector2){r.x, r.y + r.height + 4}, false);
        return CMD_BUSY;
    }
    if (a->show_files && CheckCollisionPointRec(m, view_collapse(v))) return CMD_COLLAPSE;
    if (CheckCollisionPointRec(m, v->tabs)) {
        click_tabs(a, v, m);
    } else if (a->show_panel && CheckCollisionPointRec(m, v->panel)) {
        click_panel(a, v, m);
    } else if (a->show_files && CheckCollisionPointRec(m, v->files) && m.y >= v->files.y + FILES_HEADER) {
        drag_press(a, view_file_at(a, v, m));
    }
    return CMD_BUSY;
}

void input_follow(App *a, const View *v) {
    Editor *e = app_doc(a);
    int shown = (int)((v->files.height - FILES_HEADER) / ROW_HEIGHT);
    a->files_top = clamp(a->files_top, 0, a->nentries > shown ? a->nentries - shown : 0);
    int at = v->rename_at >= 0 ? v->rename_at : v->inline_at;
    if (at >= 0 && at < a->files_top) a->files_top = at;
    if (at >= 0 && at >= a->files_top + shown - 1) a->files_top = at - shown + 2;
    if (a->show_panel) a->panel_top = clamp(a->panel_top, 0, panel_most(a, v));
    if (a->panel == PANEL_ERRORS && a->problem != a->problem_seen && a->problem >= 0) {
        int rows = view_panel_rows(a, v);
        if (a->problem < a->panel_top) a->panel_top = a->problem;
        if (a->problem >= a->panel_top + rows) a->panel_top = a->problem - rows + 1;
    }
    a->problem_seen = a->problem;
    if (e->cx == e->seen_cx && e->cy == e->seen_cy && v->rows == e->seen_rows) return;
    if (e->cy < e->top) e->top = e->cy;
    if (e->cy >= e->top + v->rows) e->top = e->cy - v->rows + 1;
    if (e->cx < e->left) e->left = e->cx;
    if (e->cx >= e->left + v->cols) e->left = e->cx - v->cols + 1;
    e->seen_cx = e->cx;
    e->seen_cy = e->cy;
    e->seen_rows = v->rows;
}
