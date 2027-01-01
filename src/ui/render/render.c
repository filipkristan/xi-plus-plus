#include "render_private.h"

const Theme *theme;
static rlRenderBatch batch;

void render_init(void) {
    batch = rlLoadRenderBatch(BATCH_BUFFERS, BATCH_QUADS);
    rlSetRenderBatchActive(&batch);
}

void render_free(void) {
    rlSetRenderBatchActive(NULL);
    rlUnloadRenderBatch(batch);
    draw_text_free();
}

void render(const App *a, const View *v) {
    theme = theme_get(a);
    BeginDrawing();
    ClearBackground(theme->face);
    draw_tools(a, v);
    draw_text(a, v);
    draw_tabs(a, v);
    draw_files(a, v);
    draw_panel(a, v);
    ui_rule(0, v->tabs.y - 1, v->width, 1);
    draw_status(a, v);
    draw_completion(a, v);
    draw_quick(a, v);
    draw_menu(a, v);
    draw_tooltip(a, v);
    draw_drag(a, v);
    draw_about(a, v);
    draw_shortcuts(a, v);
    EndDrawing();
}
