#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include "vi_private.h"

void vi_record(App *a, const char *s, int n) {
    if (!a->vi || a->vi_mode != VI_INSERT) return;
    for (int i = 0; i < n && vs.ntyped < RECORD_MAX; i++) vs.typed[vs.ntyped++] = s[i];
    if (vs.nrecord + n > RECORD_MAX) return;
    memcpy(vs.record + vs.nrecord, s, n);
    vs.nrecord += n;
}

static void escape(App *a) {
    if (a->vi_mode == VI_INSERT) {
        vi_leave_insert(a);
        if (vs.recording && vs.nrecord < RECORD_MAX) {
            vs.record[vs.nrecord++] = ESC;
            memcpy(vs.last_change, vs.record, vs.nlast = vs.nrecord);
        }
    } else {
        vi_set_mode(a, VI_NORMAL);
    }
    vi_reset_command(a);
    a->message[0] = '\0';
}

bool vi_keys(App *a, const View *v) {
    Editor *e = app_doc(a);
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (IsKeyPressed(KEY_ESCAPE)) {
        escape(a);
        return true;
    }
    if (a->vi_mode == VI_INSERT) return false;
    if (ctrl) {
        int half = v->rows / 2, dir = shift ? 0 : key(KEY_D) - key(KEY_U);
        if (key(KEY_R)) undo_redo(e);
        if (dir) {
            e->cy = clamp(e->cy + dir * half, 0, e->nlines - 1);
            e->top = clamp(e->top + dir * half, 0, e->nlines - 1);
            e->cx = clamp(e->want_cx, 0, len(e, e->cy));
        }
        return dir || key(KEY_R);
    }
    int ch, id = e->id, version = e->version, cx = e->cx, cy = e->cy;
    bool used = false;
    while (!a->prompt && a->vi_mode != VI_INSERT && app_doc(a)->id == id && (ch = GetCharPressed()) > 0) {
        if (ch < 128) vi_press(a, (char)ch);
        used = true;
    }
    if (app_doc(a)->id != id) return true;
    if (key(KEY_ENTER) || key(KEY_KP_ENTER)) vi_press(a, '\n'), used = true;
    if (key(KEY_BACKSPACE)) vi_press(a, '\b'), used = true;
    if (key(KEY_DELETE)) vi_press(a, 'x'), used = true;
    if (e->version != version && a->vi_mode != VI_INSERT) undo_record(e, cx, cy, false);
    return used;
}

void vi_searched(App *a) {
    Editor *e = app_doc(a);
    if (!e->selecting) return;
    e->cx = e->want_cx = e->ax;
    vi_set_mode(a, VI_NORMAL);
}

static void write_as(App *a, const char *path, bool force) {
    Editor *e = app_doc(a);
    if (!force && access(path, F_OK) == 0) {
        app_say(a, "%s exists, use :w! to overwrite it", path);
        return;
    }
    if (!e->path[0]) {
        if (docs_save(a, e, path)) files_refresh(a);
        return;
    }
    bool dirty = e->dirty;
    if (buffer_save(e, path)) app_say(a, "Wrote %s", path);
    else app_say(a, "Could not write %s", path);
    e->dirty = dirty;
    files_refresh(a);
}

void vi_command(App *a, const char *text) {
    Editor *e = app_doc(a);
    char name[16] = "", rest[480] = "";
    int line;
    if (visual(a)) vi_set_mode(a, VI_NORMAL);
    if (sscanf(text, "%d", &line) == 1) {
        vi_to_indent(e, line - 1);
        return;
    }
    sscanf(text, "%15s %479[^\n]", name, rest);
    bool force = strcmp(name, "w!") == 0;
    if ((strcmp(name, "w") == 0 || force) && rest[0]) {
        write_as(a, rest, force);
    } else if (strcmp(name, "w") == 0 || force) {
        prompt_save(a);
    } else if (strcmp(name, "wa") == 0) {
        docs_save_all(a);
    } else if (strcmp(name, "wq") == 0 || strcmp(name, "x") == 0) {
        prompt_save(a);
        if (!e->dirty && !a->prompt) vi_close_tab(a);
    } else if (strcmp(name, "q") == 0) {
        if (e->dirty) app_say(a, "There are unsaved changes, use :q! to discard them");
        else vi_close_tab(a);
    } else if (strcmp(name, "q!") == 0) {
        e->dirty = false;
        vi_close_tab(a);
    } else if (strcmp(name, "qa") == 0) {
        if (docs_dirty(a)) app_say(a, "There are unsaved changes in open tabs");
        else a->quit = true;
    } else if (strcmp(name, "e") == 0 && rest[0]) {
        if (docs_open(a, rest)) app_say(a, "%s %s", app_doc(a)->real[0] ? "Opened" : "New file", rest);
        files_refresh(a);
    } else if (name[0]) {
        app_say(a, "Vi: :%s isn't supported", name);
    }
}
