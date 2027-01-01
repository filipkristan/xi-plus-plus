#include "project.h"
#include "input.h"
#include "menu.h"
#include "build.h"
#include "util.h"

static bool shown(const App *a, int focus) {
    if (focus == FOCUS_FILES) return a->show_files;
    return focus != FOCUS_PANEL || a->show_panel;
}

void focus_step(App *a, int dir) {
    do a->focus = (a->focus + dir + FOCUS_COUNT) % FOCUS_COUNT;
    while (!shown(a, a->focus));
    a->focus_item = a->focus == FOCUS_PANEL ? a->panel : 0;
}

static int tools_keys(App *a, int across, bool enter) {
    a->focus_item = clamp(a->focus_item + across, 0, TOOL_COUNT);
    if (!enter || (a->focus_item < TOOL_COUNT && !view_tool_enabled(a, a->focus_item))) return CMD_NONE;
    int cmd = a->focus_item == TOOL_COUNT ? CMD_FIND : TOOLS[a->focus_item].cmd;
    if (cmd != CMD_VI) a->focus = FOCUS_TEXT;
    return cmd;
}

static int files_keys(App *a, const View *v, int across, int down, bool enter) {
    int rows = (int)((v->files.height - FILES_HEADER) / ROW_HEIGHT);
    a->focus_item = clamp(a->focus_item + down, -2, a->nentries - 1);
    if (a->focus_item >= 0 && a->focus_item < a->files_top) a->files_top = a->focus_item;
    if (a->focus_item >= a->files_top + rows) a->files_top = a->focus_item - rows + 1;
    if (a->focus_item < 0) {
        if (!enter) return CMD_NONE;
        if (a->focus_item == -2) return CMD_COLLAPSE;
        Rectangle r = view_create(v);
        menu_popup(a, POPUP_ADD, (Vector2){r.x, r.y + r.height + 4}, true);
        return CMD_BUSY;
    }
    const Entry *entry = &a->entries[a->focus_item];
    if (key(KEY_DELETE)) return CMD_DELETE;
    if (IsKeyPressed(KEY_F2)) return CMD_RENAME;
    bool dir = entry->dir, turn = dir && (entry->open ? across < 0 : across > 0);
    if (!enter && !turn) return CMD_NONE;
    if (!dir) a->focus = FOCUS_TEXT;
    files_click(a, a->focus_item);
    return CMD_BUSY;
}

static int tabs_keys(App *a, int across, bool enter) {
    if (enter) a->focus = FOCUS_TEXT;
    if (key(KEY_DELETE)) return CMD_CLOSE;
    return across < 0 ? CMD_PREV_TAB : across > 0 ? CMD_NEXT_TAB : CMD_NONE;
}

static int panel_keys(App *a, int across, int down, bool enter) {
    a->focus_item = clamp(a->focus_item + across, 0, PANEL_COUNT);
    if (across && a->focus_item < PANEL_COUNT && a->panel != a->focus_item) {
        a->panel = a->focus_item;
        a->panel_top = 0;
    }
    if (enter && a->focus_item == PANEL_COUNT) {
        a->focus = FOCUS_TEXT;
        return CMD_PANEL;
    }
    if (enter && a->panel == PANEL_TERMINAL) {
        a->focus = FOCUS_TEXT;
        a->typing = true;
    }
    if (a->panel != PANEL_ERRORS) {
        a->panel_top = down ? clamp(a->panel_top - down, 0, a->output_len) : a->panel_top;
    } else if (a->nproblems) {
        if (down) a->problem = clamp(a->problem + down, 0, a->nproblems - 1);
        if (enter && a->problem >= 0) {
            a->focus = FOCUS_TEXT;
            problems_goto(a, a->problem);
        }
    }
    return CMD_NONE;
}

int focus_keys(App *a, const View *v) {
    int across = key(KEY_RIGHT) - key(KEY_LEFT), down = key(KEY_DOWN) - key(KEY_UP);
    bool enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
    if (IsKeyPressed(KEY_ESCAPE)) {
        a->focus = FOCUS_TEXT;
        return CMD_BUSY;
    }
    if (key(KEY_TAB) && !IsKeyDown(KEY_LEFT_CONTROL) && !IsKeyDown(KEY_RIGHT_CONTROL)) {
        focus_step(a, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? -1 : 1);
        return CMD_BUSY;
    }
    switch (a->focus) {
    case FOCUS_TOOLS: return tools_keys(a, across, enter);
    case FOCUS_FILES: return files_keys(a, v, across, down, enter);
    case FOCUS_TABS: return tabs_keys(a, across, enter);
    case FOCUS_PANEL: return panel_keys(a, across, down, enter);
    }
    return CMD_NONE;
}
