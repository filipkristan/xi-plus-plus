#ifndef VIEW_H
#define VIEW_H

#include "app.h"

#define ROW_HEIGHT 28
#define PANEL_HEADER 42
#define FILES_HEADER 38

typedef struct {
    Font code, output, ui, bold;
    float cw, lh, output_cw, output_lh, ui_cw, gutter;
    int font_size;
    int width, height, rows, cols;
    Rectangle files, tabs, text, panel, status, find;
    int inline_at, inline_depth, rename_at;
} View;

typedef struct {
    int cmd;
    const char *label;
    float x, width;
} Tool;

#define TOOL_COUNT 8
extern const Tool TOOLS[TOOL_COUNT];
extern const char *const PANEL_NAMES[PANEL_COUNT];

void view_init(View *v);
void view_layout(View *v, const App *a);
void view_free(View *v);
Rectangle view_tool(int i);
bool view_tool_enabled(const App *a, int i);
Rectangle view_tab(const App *a, const View *v, int i);
Rectangle view_tab_close(const App *a, const View *v, int i);
Rectangle view_create(const View *v);
Rectangle view_collapse(const View *v);
int view_file_at(const App *a, const View *v, Vector2 m);
Rectangle view_file(const App *a, const View *v, int i);
Rectangle view_panel_tab(const View *v, int panel);
Rectangle view_panel_close(const View *v);
Rectangle view_panel_edge(const View *v);
Rectangle view_problem(const App *a, const View *v, int i);
Rectangle view_scrollbar(const Editor *e, const View *v);
Rectangle view_quick(const View *v, int count);
Rectangle view_quick_row(const View *v, int count, int i);
Rectangle view_inline(const App *a, const View *v);
int view_panel_rows(const App *a, const View *v);
const char *view_doc_name(const Editor *e);

#endif
