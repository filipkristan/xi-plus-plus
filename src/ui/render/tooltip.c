#include "render_private.h"

#define DELAY 0.6
#define AREA_ADD TOOL_COUNT
#define AREA_COLLAPSE (TOOL_COUNT + 1)

static const char *TIPS[] = {
    "New file, folder or module", "Open a file (Ctrl+O)", "Save (Ctrl+S)", "Undo (Ctrl+Z)",
    "Redo (Ctrl+Y)", "Build and run (F5)", "Stop the program (Shift+F5)", "Vi mode (F2)",
    "New file, folder or module here", "Collapse all folders",
};

static int hovered(const App *a, const View *v, Rectangle *r) {
    Vector2 m = GetMousePosition();
    if (a->menu || a->about || a->prompt) return -1;
    for (int i = 0; i < TOOL_COUNT; i++)
        if (CheckCollisionPointRec(m, *r = view_tool(i))) return i;
    if (a->show_files && CheckCollisionPointRec(m, *r = view_create(v))) return AREA_ADD;
    if (a->show_files && CheckCollisionPointRec(m, *r = view_collapse(v))) return AREA_COLLAPSE;
    return -1;
}

void draw_tooltip(const App *a, const View *v) {
    static int last = -1;
    static double since;
    Rectangle r;
    int over = hovered(a, v, &r);
    if (over != last) {
        last = over;
        since = GetTime();
    }
    if (over < 0 || GetTime() - since < DELAY) return;
    const char *text = TIPS[over];
    float w = strlen(text) * v->ui_cw + 20, x = r.x + r.width / 2 - w / 2;
    if (x + w > v->width - 4) x = v->width - 4 - w;
    Rectangle tip = {x > 4 ? x : 4, r.y + r.height + 6, w, 28};
    ui_bordered(tip, 5, theme->popup, theme->edge);
    ui_text(v->ui, text, tip.x + 10, ui_middle(tip), theme->ink);
}
