#include "input.h"
#include "input_private.h"

static int focused_shortcut(void) {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int cmd = input_shortcut(ctrl, shift, false);
    return cmd == CMD_NONE ? CMD_BUSY : cmd;
}

void input_update(App *a, const View *v) {
    Vector2 m = GetMousePosition();
    bool free = !a->menu && !a->about;
    bool edge = a->show_panel && CheckCollisionPointRec(m, view_panel_edge(v));
    SetMouseCursor(!free ? MOUSE_CURSOR_DEFAULT : edge ? MOUSE_CURSOR_RESIZE_NS
                   : CheckCollisionPointRec(m, v->text) ? MOUSE_CURSOR_IBEAM : MOUSE_CURSOR_DEFAULT);
    if (a->prompt) {
        bool in_find = a->prompt == PROMPT_FIND && CheckCollisionPointRec(m, v->find);
        bool in_box = (v->inline_at >= 0 || v->rename_at >= 0) && CheckCollisionPointRec(m, view_inline(a, v));
        if (in_box && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int at = (int)((m.x - view_inline(a, v).x - 6) / v->ui_cw + 0.5f);
            at = at < 0 ? 0 : at > a->input_len ? a->input_len : at;
            field_select(a, at, at);
        }
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || in_find || in_box) {
            prompt_update(a);
            return;
        }
        if (a->prompt == PROMPT_OPEN && open_click(a, v)) return;
        prompt_away(a);
    }
    if (drag_update(a, v) || (free && input_resize_panel(a, v))) return;
    if (!a->show_panel || a->panel != PANEL_TERMINAL) a->typing = false;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(m, v->panel)) a->typing = false;
    int id = app_doc(a)->id, cmd = menu_update(a, v);
    if (!a->menu && cmd <= CMD_BUSY) context_clear(a);
    if (cmd == CMD_NONE) cmd = context_click(a, v);
    if (cmd == CMD_NONE) {
        input_wheel(a, v);
        cmd = input_click_chrome(a, v);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) a->focus = FOCUS_TEXT;
        if (a->typing) {
            bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL), grave = ctrl && IsKeyPressed(KEY_GRAVE);
            if (cmd == CMD_NONE) cmd = input_zoom(ctrl);
            if (cmd == CMD_NONE) cmd = input_shortcut(grave, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT), false);
            if (cmd == CMD_NONE) term_keys(a);
        } else if (IsKeyPressed(KEY_F6)) {
            focus_step(a, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? -1 : 1);
            cmd = CMD_BUSY;
        } else if (cmd == CMD_NONE && context_keys(a, v)) {
            cmd = CMD_BUSY;
        } else if (cmd == CMD_NONE && a->focus != FOCUS_TEXT) {
            cmd = focus_keys(a, v);
            if (cmd == CMD_NONE) cmd = focused_shortcut();
        }
    }
    if (a->typing) input_command(a, cmd);
    else if (app_doc(a)->id == id) input_edit(a, v, cmd);
}
