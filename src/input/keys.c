#include "input_private.h"

static bool selection_spans_lines(const Editor *e) {
    return selection_active(e) && e->ay != e->cy;
}

static bool edit_keys(App *a, Editor *e, bool ctrl, bool shift, bool *typed) {
    bool keep = false;
    int ch;
    while ((ch = GetCharPressed()) > 0) {
        if (ctrl || ch >= 128) continue;
        char c = (char)ch;
        selection_delete(e);
        pairs_type(e, c);
        vi_record(a, &c, 1);
        keep = syntax_is_word(c);
        *typed = true;
    }
    if (ctrl && IsKeyPressed(KEY_A)) selection_all(e);
    if (key(KEY_ENTER) || key(KEY_KP_ENTER)) {
        selection_delete(e);
        pairs_newline(e);
        vi_record(a, "\n", 1);
        keep = *typed = false;
    }
    if (key(KEY_TAB) && !ctrl) {
        if (shift) {
            edit_unindent(e);
        } else if (selection_spans_lines(e)) {
            edit_indent(e);
        } else {
            selection_delete(e);
            buffer_type(e, "    ", TAB_WIDTH - e->cx % TAB_WIDTH);
            vi_record(a, "\t", 1);
        }
        keep = *typed = false;
    }
    if (key(KEY_BACKSPACE)) {
        keep = e->complete.count > 0 && !selection_active(e);
        if (selection_delete(e)) keep = false;
        else if (ctrl) edit_delete_word_left(e);
        else if (!pairs_backspace(e)) buffer_backspace(e);
        vi_record(a, "\b", 1);
        *typed = false;
    }
    if (key(KEY_DELETE)) {
        if (selection_delete(e)) keep = false;
        else if (ctrl) edit_delete_word_right(e);
        else buffer_delete(e);
        keep = *typed = false;
    }
    return keep;
}

static bool move_keys(Editor *e, const View *v, bool ctrl, bool alt) {
    bool vertical = false;
    int last = e->nlines - 1;
    if (key(KEY_LEFT)) {
        if (ctrl) edit_word_left(e);
        else if (e->cx > 0) e->cx--;
        else if (e->cy > 0) e->cx = e->lines[--e->cy].len;
    }
    if (key(KEY_RIGHT)) {
        if (ctrl) edit_word_right(e);
        else if (e->cx < e->lines[e->cy].len) e->cx++;
        else if (e->cy < last) e->cy++, e->cx = 0;
    }
    if (!alt && key(KEY_UP) && e->cy > 0) e->cy--, vertical = true;
    if (!alt && key(KEY_DOWN) && e->cy < last) e->cy++, vertical = true;
    if (key(KEY_PAGE_UP)) e->cy = clamp(e->cy - v->rows, 0, last), vertical = true;
    if (key(KEY_PAGE_DOWN)) e->cy = clamp(e->cy + v->rows, 0, last), vertical = true;
    if (key(KEY_HOME)) {
        int indent = line_indent(&e->lines[e->cy]);
        e->cx = e->cx == indent ? 0 : indent;
    }
    if (key(KEY_END)) e->cx = e->lines[e->cy].len;
    if (ctrl && key(KEY_HOME)) e->cy = 0, e->cx = 0;
    if (ctrl && key(KEY_END)) e->cy = last, e->cx = e->lines[last].len;
    return vertical;
}

void input_edit(App *a, const View *v, int cmd) {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    bool alt = IsKeyDown(KEY_LEFT_ALT);
    Editor *e = app_doc(a);
    const Language *lang = lang_for_path(e->path);
    int id = e->id, old_cx = e->cx, old_cy = e->cy, old_version = e->version;
    bool keep = false, vertical = false, typed = false;
    if (a->vi) {
        vi_sync(a);
        if (cmd == CMD_NONE && vi_keys(a, v)) return;
    }
    if (cmd == CMD_NONE) cmd = input_shortcut(ctrl, shift, alt);
    if (cmd == CMD_NONE && a->vi && a->vi_mode != VI_INSERT) {
        if (move_keys(e, v, ctrl, alt)) e->cx = clamp(e->want_cx, 0, e->lines[e->cy].len);
        else if (e->cx != old_cx) e->want_cx = e->cx;
        input_mouse(e, v, shift);
        return;
    }
    if (cmd != CMD_NONE) {
        complete_close(e);
        undo_record(e, old_cx, old_cy, false);
        input_command(a, cmd);
        if (app_doc(a)->id != id) return;
    } else if (complete_keys(e)) {
        if (e->version != old_version) vi_record(a, e->lines[e->cy].s + old_cx, e->cx - old_cx);
    } else {
        keep = edit_keys(a, e, ctrl, shift, &typed);
        int bx = e->cx, by = e->cy;
        vertical = move_keys(e, v, ctrl, alt);
        if (e->cx != bx || e->cy != by) {
            if (shift) selection_anchor(e, bx, by);
            else selection_clear(e);
        }
        input_mouse(e, v, shift);
    }
    if (!a->vi || a->vi_mode != VI_INSERT) undo_record(e, old_cx, old_cy, typed);
    if (keep) complete_refresh(e, lang);
    else if (e->cx != old_cx || e->cy != old_cy || e->version != old_version) complete_close(e);
    if (vertical) e->cx = e->want_cx < e->lines[e->cy].len ? e->want_cx : e->lines[e->cy].len;
    else e->want_cx = e->cx;
}
