#include "shortcuts.h"
#include "util.h"

static const Shortcut FILES[] = {
    {"Ctrl+N", "New file"},
    {"Ctrl+Shift+N", "New C .c/.h pair"},
    {"Ctrl+O", "Open a file"},
    {"Ctrl+S", "Save"},
    {"Ctrl+Shift+S", "Save as"},
    {"Ctrl+W", "Close the tab"},
    {"Ctrl+Tab", "Next tab"},
    {"Ctrl+Shift+Tab", "Previous tab"},
};
static const Shortcut TEXT_SIZE[] = {
    {"Ctrl+=", "Larger text"},
    {"Ctrl+-", "Smaller text"},
    {"Ctrl+0", "Reset the text size"},
};
static const Shortcut SEARCH[] = {
    {"Ctrl+F", "Find"},
    {"F3", "Find next"},
    {"Shift+F3", "Find previous"},
    {"Ctrl+G", "Go to line"},
};
static const Shortcut EDITING[] = {
    {"Ctrl+Z", "Undo"},
    {"Ctrl+Y", "Redo"},
    {"Ctrl+X", "Cut"},
    {"Ctrl+C", "Copy"},
    {"Ctrl+V", "Paste"},
    {"Ctrl+D", "Duplicate the line"},
    {"Ctrl+/", "Toggle comment"},
    {"Tab", "Indent"},
    {"Shift+Tab", "Unindent"},
    {"Alt+Up/Down", "Move the line"},
    {"Ctrl+Backspace", "Delete the word before"},
    {"Ctrl+Delete", "Delete the word after"},
};
static const Shortcut MOVING[] = {
    {"Ctrl+Left/Right", "Jump by word"},
    {"Ctrl+Home/End", "Start or end of the file"},
    {"Shift+arrows", "Select text"},
    {"Ctrl+A", "Select all"},
};
static const Shortcut BUILDING[] = {
    {"F5", "Build and run"},
    {"F7", "Build"},
    {"Shift+F5", "Stop"},
    {"F8", "Next problem"},
    {"Shift+F8", "Previous problem"},
};
static const Shortcut WINDOW[] = {
    {"F1", "This list"},
    {"F2", "Vi mode on or off"},
    {"Ctrl+`", "Terminal"},
    {"F6", "Next area"},
    {"F10", "Menus"},
    {"Shift+F10", "Right-click menu"},
    {"Esc", "Return to the editor"},
};
static const Shortcut FILE_LIST[] = {
    {"Enter", "Open"},
    {"F2", "Rename"},
    {"Delete", "Delete"},
    {"Ctrl+X", "Cut"},
    {"Ctrl+V", "Paste, moving it there"},
};

#define KEYS(a) a, sizeof a / sizeof *a

const ShortcutGroup SHORTCUTS[SHORTCUT_GROUPS] = {
    {"Files", KEYS(FILES)},
    {"Text size", KEYS(TEXT_SIZE)},
    {"Search", KEYS(SEARCH)},
    {"Editing", KEYS(EDITING)},
    {"Moving", KEYS(MOVING)},
    {"Building", KEYS(BUILDING)},
    {"Window", KEYS(WINDOW)},
    {"File list", KEYS(FILE_LIST)},
};

static int columns(const View *v) {
    int n = (v->width - 80) / SHORTCUT_WIDTH;
    return n < 1 ? 1 : n > 3 ? 3 : n;
}

int shortcuts_place(const View *v, int group, int *column) {
    int total = 0, row = 0;
    for (int i = 0; i < SHORTCUT_GROUPS; i++) total += SHORTCUTS[i].count + 2;
    *column = 0;
    for (int i = 0; i <= group; i++) {
        int size = SHORTCUTS[i].count + 2;
        if (*column < columns(v) - 1 && row + size / 2 > total / columns(v)) row = 0, ++*column;
        if (i < group) row += size;
    }
    return row;
}

static int tallest(const View *v) {
    int most = 0, column;
    for (int i = 0; i < SHORTCUT_GROUPS; i++) {
        int end = shortcuts_place(v, i, &column) + SHORTCUTS[i].count + 1;
        if (end > most) most = end;
    }
    return most;
}

Rectangle shortcuts_box(const View *v) {
    float w = columns(v) * SHORTCUT_WIDTH + 40, h = tallest(v) * SHORTCUT_ROW + SHORTCUT_HEADER + 16;
    if (h > v->height - 24) h = v->height - 24;
    return (Rectangle){(int)(v->width - w) / 2, (int)(v->height - h) / 2, w, h};
}

int shortcuts_most(const View *v) {
    int most = tallest(v) - (int)((shortcuts_box(v).height - SHORTCUT_HEADER - 16) / SHORTCUT_ROW);
    return most > 0 ? most : 0;
}

bool shortcuts_scroll(App *a, const View *v) {
    int most = shortcuts_most(v), by = key(KEY_DOWN) - key(KEY_UP) + 8 * (key(KEY_PAGE_DOWN) - key(KEY_PAGE_UP));
    by -= (int)(GetMouseWheelMove() * 3);
    a->about_top += by;
    if (a->about_top > most) a->about_top = most;
    if (a->about_top < 0) a->about_top = 0;
    return by != 0;
}
