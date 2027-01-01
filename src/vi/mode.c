#include "vi_private.h"

ViState vs;

void vi_reset_command(App *a) {
    vs.count = vs.op_count = 0;
    vs.op = vs.waiting = 0;
    a->vi_pending[0] = '\0';
}

void vi_set_mode(App *a, int mode) {
    Editor *e = app_doc(a);
    a->vi_mode = mode;
    e->visual = mode == VI_VISUAL ? VISUAL_CHARS : mode == VI_LINES ? VISUAL_LINES : VISUAL_NONE;
    if (!e->visual) e->selecting = false;
}

void vi_start_insert(App *a) {
    vs.ntyped = 0;
    vi_set_mode(a, VI_INSERT);
}

void vi_leave_insert(App *a) {
    Editor *e = app_doc(a);
    complete_close(e);
    for (int i = 1; i < vs.insert_count; i++)
        for (int k = 0; k < vs.ntyped; k++) vi_type(a, vs.typed[k]);
    vs.insert_count = 0;
    vi_set_mode(a, VI_NORMAL);
    if (e->cx > 0) e->cx--;
    e->want_cx = e->cx;
    if (!vs.replaying) undo_record(e, vs.insert_x, vs.insert_y, false);
}

void vi_start_visual(App *a, int mode) {
    Editor *e = app_doc(a);
    if (!visual(a)) {
        e->ax = e->cx;
        e->ay = e->cy;
    }
    vi_set_mode(a, mode);
    e->selecting = true;
}

void vi_toggle(App *a) {
    a->vi = !a->vi;
    for (int i = 0; i < a->ndocs; i++) selection_clear(a->docs[i]);
    vi_reset_command(a);
    vi_set_mode(a, VI_NORMAL);
    settings_save(a);
    app_say(a, a->vi ? "Vi mode on, press i to type and Esc to go back" : "Vi mode off");
}

const char *vi_mode_name(const App *a) {
    static const char *NAMES[] = {"NORMAL", "INSERT", "VISUAL", "V-LINE"};
    return NAMES[a->vi_mode];
}

void vi_sync(App *a) {
    Editor *e = app_doc(a);
    if (e->id != vs.last_doc) {
        vs.last_doc = e->id;
        vi_reset_command(a);
        vi_set_mode(a, VI_NORMAL);
    }
    if (a->vi_mode == VI_INSERT) return;
    if (visual(a) && !(e->selecting && e->visual)) vi_set_mode(a, VI_NORMAL);
    if (a->vi_mode == VI_NORMAL && selection_active(e) && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        bool forward = e->ay < e->cy || (e->ay == e->cy && e->ax < e->cx);
        if (forward && e->cx > 0) e->cx--;
        if (!forward && e->ax > 0) e->ax--;
        vi_set_mode(a, VI_VISUAL);
    }
    int most = len(e, e->cy) - (a->vi_mode == VI_NORMAL ? 1 : 0);
    e->cx = clamp(e->cx, 0, most > 0 ? most : 0);
}
