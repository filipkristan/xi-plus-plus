#include "project.h"
#include "render_private.h"

bool ui_deleting(const App *a, const char *path) {
    char other[600];
    if (strcmp(path, a->deleting) == 0) return true;
    files_partner(a->deleting, other, sizeof other);
    return other[0] && strcmp(path, other) == 0;
}

void draw_inline(const App *a, const View *v) {
    if (v->inline_at < 0 && v->rename_at < 0) return;
    Rectangle box = view_inline(a, v);
    float x = box.x + 6, mid = ui_middle(box);
    ui_bordered(box, 4, theme->edit, a->message[0] ? theme->red : theme->accent);
    if (a->prompt == PROMPT_FOLDER) icon_arrow(x - 13, mid, false, theme->dim);
    ui_clip((Rectangle){box.x + 2, box.y, box.width - 4, box.height});
    ui_selection(a, v, x, mid);
    ui_text(v->ui, a->input, x, mid, theme->ink);
    if (a->prompt == PROMPT_PAIR) ui_text(v->ui, ".c/.h", x + (a->input_len + 1) * v->ui_cw, mid, theme->faint);
    ui_caret(a, v, x, mid);
    ui_clip((Rectangle){v->files.x, v->files.y + FILES_HEADER, v->files.width, v->files.height - FILES_HEADER});
}
