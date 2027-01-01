#include "render_private.h"

#define KEYS_WIDTH 144

void draw_shortcuts(const App *a, const View *v) {
    if (a->about != ABOUT_KEYS) return;
    Rectangle box = shortcuts_box(v);
    int most = shortcuts_most(v), top = a->about_top < most ? a->about_top : most;
    ui_bordered(box, 10, theme->popup, theme->edge);
    ui_text(v->bold, "Keyboard shortcuts", box.x + 24, box.y + 28, theme->accent);
    ui_text_right(v, most ? "Up/Down, Esc" : "Esc to close", box.x + box.width - 24, box.y + 28, theme->dim);
    ui_clip((Rectangle){box.x, box.y + SHORTCUT_HEADER - 12, box.width, box.height - SHORTCUT_HEADER});
    for (int i = 0; i < SHORTCUT_GROUPS; i++) {
        int column, row = shortcuts_place(v, i, &column) - top;
        float x = box.x + 24 + column * SHORTCUT_WIDTH, y = box.y + SHORTCUT_HEADER + row * SHORTCUT_ROW;
        ui_text(v->bold, SHORTCUTS[i].name, x, y, theme->ink);
        for (int k = 0; k < SHORTCUTS[i].count; k++) {
            y += SHORTCUT_ROW;
            ui_text(v->ui, SHORTCUTS[i].items[k].keys, x, y, theme->accent);
            ui_text(v->ui, SHORTCUTS[i].items[k].does, x + KEYS_WIDTH, y, theme->dim);
        }
    }
    EndScissorMode();
}
