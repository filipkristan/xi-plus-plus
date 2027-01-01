#include <string.h>
#include "project.h"
#include "assets.h"
#include "menu.h"
#include "input.h"
#include "editor.h"
#include "view.h"
#include "util.h"

#define UI_SIZE 18

#define TOP_HEIGHT 88
#define FILES_WIDTH 220
#define TABS_HEIGHT 37
#define PANEL_HEIGHT 176
#define STATUS_HEIGHT 28

const char *const PANEL_NAMES[PANEL_COUNT] = {"Errors", "Output", "Terminal"};

const Tool TOOLS[TOOL_COUNT] = {
    {CMD_NEW_MENU, NULL, 10, 32},
    {CMD_OPEN, NULL, 44, 32},
    {CMD_SAVE, NULL, 78, 32},
    {CMD_UNDO, NULL, 122, 32},
    {CMD_REDO, NULL, 156, 32},
    {CMD_RUN, "Run", 204, 74},
    {CMD_STOP, "Stop", 284, 76},
    {CMD_VI, "Vi", 366, 68},
};

void view_init(View *v) {
    v->ui = font_load(false, UI_SIZE);
    v->bold = font_load(true, UI_SIZE);
    v->ui_cw = MeasureTextEx(v->ui, "M", UI_SIZE, 0).x;
    v->font_size = 0;
}

static void layout_fonts(View *v, int size) {
    if (v->font_size == size) return;
    if (v->font_size) {
        UnloadFont(v->code);
        UnloadFont(v->output);
    }
    v->font_size = size;
    v->code = font_load(false, size);
    v->output = font_load(false, size - 2);
    v->cw = MeasureTextEx(v->code, "M", size, 0).x;
    v->lh = size + 4;
    v->output_cw = MeasureTextEx(v->output, "M", size - 2, 0).x;
    v->output_lh = size + 2;
    v->gutter = v->cw * 5 + 38;
}

static void layout_inline(View *v, const App *a) {
    char dir[512];
    v->inline_at = v->rename_at = -1;
    v->inline_depth = 0;
    if (!prompt_inline(a)) return;
    if (a->prompt == PROMPT_RENAME) {
        v->rename_at = files_find(a, a->renaming);
        return;
    }
    create_folder(a, dir, sizeof dir);
    int n = (int)strlen(dir);
    if (n) dir[n - 1] = '\0';
    int row = n ? files_find(a, dir) : -1;
    v->inline_at = row + 1;
    v->inline_depth = row >= 0 ? a->entries[row].depth + 1 : 0;
}

void view_layout(View *v, const App *a) {
    layout_fonts(v, a->font_size);
    v->width = GetScreenWidth();
    v->height = GetScreenHeight();
    float left = a->show_files ? FILES_WIDTH : 0;
    float bottom = v->height - STATUS_HEIGHT;
    float right = v->width - left, text = TOP_HEIGHT + TABS_HEIGHT;
    float most = bottom - text - 3 * v->lh, least = PANEL_HEADER + 2 * v->output_lh;
    float panel = a->panel_height ? a->panel_height : PANEL_HEIGHT;
    panel = panel > most ? most : panel < least ? least : panel;
    if (!a->show_panel) panel = 0;
    v->find = (Rectangle){v->width - 268, 46, 252, 30};
    v->files = (Rectangle){0, TOP_HEIGHT, left, bottom - TOP_HEIGHT};
    v->tabs = (Rectangle){left, TOP_HEIGHT, right, TABS_HEIGHT};
    v->text = (Rectangle){left, text, right, bottom - panel - text};
    v->panel = (Rectangle){left, bottom - panel, right, panel};
    v->status = (Rectangle){0, bottom, v->width, STATUS_HEIGHT};
    v->rows = (int)(v->text.height / v->lh);
    v->cols = (int)((right - v->gutter - 14) / v->cw);
    if (v->rows < 1) v->rows = 1;
    if (v->cols < 1) v->cols = 1;
    layout_inline(v, a);
}

void view_free(View *v) {
    UnloadFont(v->code);
    UnloadFont(v->output);
    UnloadFont(v->ui);
    UnloadFont(v->bold);
}

Rectangle view_tool(int i) {
    return (Rectangle){TOOLS[i].x, 46, TOOLS[i].width, 30};
}

bool view_tool_enabled(const App *a, int i) {
    const Editor *e = app_doc(a);
    switch (TOOLS[i].cmd) {
    case CMD_SAVE: return e->dirty || !e->path[0];
    case CMD_UNDO: return undo_can(e, false);
    case CMD_REDO: return undo_can(e, true);
    case CMD_STOP: return a->running;
    }
    return true;
}

const char *view_doc_name(const Editor *e) {
    if (!e->path[0]) return "untitled";
    return path_base(e->path);
}

Rectangle view_tab(const App *a, const View *v, int i) {
    float x = 0, at = 0, width = 0, shift = 0;
    for (int k = 0; k < a->ndocs; k++) {
        float w = strlen(view_doc_name(a->docs[k])) * v->ui_cw + 54;
        if (k == i) at = x, width = w;
        x += w;
        if (k == a->active && x > v->tabs.width) shift = x - v->tabs.width;
    }
    return (Rectangle){v->tabs.x + at - shift, v->tabs.y, width, v->tabs.height};
}

Rectangle view_tab_close(const App *a, const View *v, int i) {
    Rectangle r = view_tab(a, v, i);
    return (Rectangle){r.x + r.width - 30, r.y + 8, 22, 22};
}

Rectangle view_create(const View *v) {
    return (Rectangle){v->files.x + v->files.width - 36, v->files.y + 8, 24, 24};
}

Rectangle view_collapse(const View *v) {
    Rectangle r = view_create(v);
    return (Rectangle){r.x - 30, r.y, r.width, r.height};
}

int view_file_at(const App *a, const View *v, Vector2 m) {
    for (int i = a->files_top; i < a->nentries; i++)
        if (CheckCollisionPointRec(m, view_file(a, v, i))) return i;
    return -1;
}

Rectangle view_file(const App *a, const View *v, int i) {
    int shift = v->inline_at >= 0 && i >= v->inline_at;
    float y = v->files.y + FILES_HEADER + (i - a->files_top + shift) * ROW_HEIGHT;
    return (Rectangle){v->files.x + 8, y, v->files.width - 16, ROW_HEIGHT - 2};
}

Rectangle view_panel_tab(const View *v, int panel) {
    float x = v->panel.x + 18;
    for (int i = 0; i < panel; i++) x += strlen(PANEL_NAMES[i]) * v->ui_cw + 24;
    return (Rectangle){x, v->panel.y + 4, strlen(PANEL_NAMES[panel]) * v->ui_cw, 32};
}

Rectangle view_panel_edge(const View *v) {
    return (Rectangle){v->panel.x, v->panel.y - 3, v->panel.width, 7};
}

Rectangle view_panel_close(const View *v) {
    return (Rectangle){v->panel.x + v->panel.width - 36, v->panel.y + 8, 24, 24};
}

Rectangle view_problem(const App *a, const View *v, int i) {
    float y = v->panel.y + PANEL_HEADER + (i - a->panel_top) * ROW_HEIGHT;
    return (Rectangle){v->panel.x + 8, y, v->panel.width - 16, ROW_HEIGHT - 2};
}

int view_panel_rows(const App *a, const View *v) {
    return (int)((v->panel.height - PANEL_HEADER) / (a->panel == PANEL_ERRORS ? ROW_HEIGHT : v->output_lh));
}

Rectangle view_scrollbar(const Editor *e, const View *v) {
    float track = v->text.height - 8, total = e->nlines - 1 + v->rows;
    float h = track * v->rows / total;
    if (h < 24) h = 24;
    float y = e->nlines > 1 ? (track - h) * e->top / (e->nlines - 1) : 0;
    return (Rectangle){v->text.x + v->text.width - 9, v->text.y + 4 + y, 5, h};
}

Rectangle view_quick(const View *v, int count) {
    float w = v->width - 16 < 720 ? v->width - 16 : 720, h = count * ROW_HEIGHT + 12;
    return (Rectangle){8, v->status.y - h - 4, w, h};
}

Rectangle view_quick_row(const View *v, int count, int i) {
    Rectangle box = view_quick(v, count);
    return (Rectangle){box.x + 6, box.y + 6 + i * ROW_HEIGHT, box.width - 12, ROW_HEIGHT - 2};
}

Rectangle view_inline(const App *a, const View *v) {
    int depth = v->rename_at >= 0 ? a->entries[v->rename_at].depth : v->inline_depth;
    Rectangle r = view_file(a, v, v->rename_at >= 0 ? v->rename_at : v->inline_at);
    if (v->rename_at < 0) r.y -= ROW_HEIGHT;
    float x = r.x + 20 + depth * 16;
    return (Rectangle){x, r.y, r.x + r.width - x, r.height};
}
