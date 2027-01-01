#include <ctype.h>
#include <string.h>
#include "check_flags.h"
#include "menu.h"
#include "build.h"
#include "app.h"
#include "shortcuts.h"
#include "util.h"

#define MENU_COLS 37
#define ITEM_HEIGHT 28
#define PADDING 6
#define SEPARATOR_HEIGHT 11
#define EDGE 4

static const MenuItem FILE_ITEMS[] = {
    {"New", "Ctrl+N", CMD_NEW, 'n'},
    {"New file...", "", CMD_NEW_FILE, 'f'},
    {"New folder...", "", CMD_NEW_FOLDER, 'r'},
    {"New C .c/.h pair...", "", CMD_PAIR, 'c'},
    {"Open...", "Ctrl+O", CMD_OPEN, 'o'},
    {"Save", "Ctrl+S", CMD_SAVE, 's'},
    {"Save as...", "Ctrl+Shift+S", CMD_SAVE_AS, 'a'},
    {"Rename...", "", CMD_RENAME, 'm'},
    {"Delete...", "", CMD_DELETE, 't'},
    {"Close", "Ctrl+W", CMD_CLOSE, 'l'},
};
static const MenuItem EDIT_ITEMS[] = {
    {"Undo", "Ctrl+Z", CMD_UNDO, 'u'},
    {"Redo", "Ctrl+Y", CMD_REDO, 'r'},
    {"Cut", "Ctrl+X", CMD_CUT, 't'},
    {"Copy", "Ctrl+C", CMD_COPY, 'c'},
    {"Paste", "Ctrl+V", CMD_PASTE, 'p'},
    {"Toggle comment", "Ctrl+/", CMD_COMMENT, 'g'},
    {"Indent lines", "Tab", CMD_INDENT, 'i'},
    {"Unindent lines", "Shift+Tab", CMD_UNINDENT, 'n'},
    {"Duplicate line", "Ctrl+D", CMD_DUPLICATE, 'd'},
    {"Move line up", "Alt+Up", CMD_LINE_UP, 'm'},
    {"Move line down", "Alt+Down", CMD_LINE_DOWN, 'w'},
};
static const MenuItem SEARCH_ITEMS[] = {
    {"Find...", "Ctrl+F", CMD_FIND, 'f'},
    {"Find next", "F3", CMD_FIND_NEXT, 'n'},
    {"Find previous", "Shift+F3", CMD_FIND_PREV, 'p'},
    {"Go to line...", "Ctrl+G", CMD_GOTO, 'g'},
};
static const MenuItem VIEW_ITEMS[] = {
    {"Dark mode", "", CMD_THEME, 'd'},
    {"Vi mode", "F2", CMD_VI, 'v'},
    {"Larger text", "Ctrl+=", CMD_ZOOM_IN, 'l'},
    {"Smaller text", "Ctrl+-", CMD_ZOOM_OUT, 's'},
    {"Reset text size", "Ctrl+0", CMD_ZOOM_RESET, 'z'},
    {"Show files", "", CMD_FILES, 'f'},
    {"Show panel", "", CMD_PANEL, 'p'},
    {"Errors", "", CMD_ERRORS, 'e'},
    {"Output", "", CMD_OUTPUT, 'o'},
    {"Terminal", "Ctrl+`", CMD_TERMINAL, 't'},
    {"Next area", "F6", CMD_NEXT_AREA, 'a'},
    {"Next tab", "Ctrl+Tab", CMD_NEXT_TAB, 'n'},
    {"Previous tab", "Ctrl+Shift+Tab", CMD_PREV_TAB, 'r'},
};
static const MenuItem BUILD_ITEMS[] = {
    {"Run", "F5", CMD_RUN, 'r'},
    {"Build", "F7", CMD_BUILD, 'b'},
    {"Stop", "Shift+F5", CMD_STOP, 's'},
    {"Next problem", "F8", CMD_NEXT_PROBLEM, 'n'},
    {"Previous problem", "Shift+F8", CMD_PREV_PROBLEM, 'p'},
    SEPARATOR,
    {"Build with", "", CMD_BUILDER, 'w'},
    {"C standard", "", CMD_C_STD, 'c'},
};
static const MenuItem SETTINGS_ITEMS[] = {
    {"Check for memory leaks", "", CMD_CHECK_LEAKS, 'm'},
    {"Check uninitialized variables", "", CMD_CHECK_UNINIT, 'i'},
    {"Check unused variables", "", CMD_CHECK_VARS, 'v'},
    {"Check unused functions", "", CMD_CHECK_FUNCS, 'f'},
    {"Check use after free", "", CMD_CHECK_FREES, 'u'},
    {"Check missing NULL checks", "", CMD_CHECK_NULLS, 'n'},
    {"Check returned local addresses", "", CMD_CHECK_LOCALS, 'r'},
    {"Check unsafe string functions", "", CMD_CHECK_STRINGS, 's'},
    {"Check = in conditions", "", CMD_CHECK_ASSIGN, 'o'},
    SEPARATOR,
    {"Run with sanitizers", "", CMD_SANITIZE, 'z'},
};
static const MenuItem HELP_ITEMS[] = {
    {"Keyboard shortcuts", "F1", CMD_KEYS, 'k'},
    {"About xi++", "", CMD_ABOUT, 'a'},
};

#define ITEMS(a) a, sizeof a / sizeof *a

const Menu MENUS[MENU_COUNT] = {
    {"File", ITEMS(FILE_ITEMS), 'F'},
    {"Edit", ITEMS(EDIT_ITEMS), 'E'},
    {"Search", ITEMS(SEARCH_ITEMS), 'S'},
    {"View", ITEMS(VIEW_ITEMS), 'V'},
    {"Build", ITEMS(BUILD_ITEMS), 'B'},
    {"Settings", ITEMS(SETTINGS_ITEMS), 'T'},
    {"Help", ITEMS(HELP_ITEMS), 'H'},
};

Rectangle menu_title_rect(const View *v, int menu) {
    float x = 8;
    for (int i = 0; i < menu; i++) x += strlen(MENUS[i].name) * v->ui_cw + 20;
    return (Rectangle){x, 5, strlen(MENUS[menu].name) * v->ui_cw + 20, 28};
}

static float row_height(const MenuItem *item) {
    return item->label ? ITEM_HEIGHT : SEPARATOR_HEIGHT;
}

const Menu *menu_current(const App *a) {
    if (a->menu > MENU_COUNT) return &POPUPS[a->menu - MENU_COUNT - 1];
    return a->menu ? &MENUS[a->menu - 1] : NULL;
}

Rectangle menu_box(const App *a, const View *v) {
    const Menu *menu = menu_current(a);
    float w = MENU_COLS * v->ui_cw, h = 2 * PADDING;
    for (int i = 0; i < menu->count; i++) h += row_height(&menu->items[i]);
    if (a->menu <= MENU_COUNT) {
        Rectangle title = menu_title_rect(v, a->menu - 1);
        return (Rectangle){title.x, title.y + title.height + 2, w, h};
    }
    float x = a->popup_at.x, y = a->popup_at.y;
    if (x + w > v->width - EDGE) x = v->width - EDGE - w;
    if (y + h > v->height - EDGE) y = y - h > EDGE ? y - h : v->height - EDGE - h;
    return (Rectangle){x > EDGE ? x : EDGE, y > EDGE ? y : EDGE, w, h};
}

Rectangle menu_item(const App *a, const View *v, int item) {
    const Menu *menu = menu_current(a);
    Rectangle box = menu_box(a, v);
    float y = box.y + PADDING;
    for (int i = 0; i < item; i++) y += row_height(&menu->items[i]);
    return (Rectangle){box.x + PADDING, y, box.width - 2 * PADDING, row_height(&menu->items[item])};
}

const char *menu_hint(const App *a, const MenuItem *item) {
    char dir[600];
    if (item->cmd == CMD_BUILDER) return builder_name(a->single_file ? BUILDER_NONE : builder_detect(a, dir, sizeof dir));
    return item->cmd == CMD_C_STD ? C_STANDARDS[a->c_std].label : item->keys;
}

bool menu_checked(const App *a, int cmd) {
    if (cmd >= CMD_CHECK_LEAKS && cmd <= CMD_SANITIZE) return a->checks & CHECK_SETTINGS[cmd - CMD_CHECK_LEAKS].flag;
    switch (cmd) {
    case CMD_THEME: return a->dark;
    case CMD_VI: return a->vi;
    case CMD_FILES: return a->show_files;
    case CMD_PANEL: return a->show_panel;
    }
    return false;
}

static void open_menu(App *a, int menu) {
    a->menu = (menu + MENU_COUNT) % MENU_COUNT + 1;
    a->menu_item = 0;
}

static bool menu_opened(App *a) {
    static bool alone;
    int pressed;
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (IsKeyPressed(KEY_LEFT_ALT)) alone = true;
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || !IsWindowFocused()) alone = false;
    while ((pressed = GetKeyPressed())) {
        if (pressed != KEY_LEFT_ALT) alone = false;
        for (int i = 0; IsKeyDown(KEY_LEFT_ALT) && i < MENU_COUNT; i++) {
            if (pressed != MENUS[i].hot) continue;
            open_menu(a, i);
            return true;
        }
    }
    if (!(IsKeyPressed(KEY_F10) && !shift) && !(alone && IsKeyReleased(KEY_LEFT_ALT))) return false;
    alone = false;
    open_menu(a, 0);
    return true;
}

static int menu_letter(const Menu *menu) {
    int c = GetCharPressed();
    if (!c && IsKeyDown(KEY_LEFT_ALT)) c = GetKeyPressed();
    for (int i = 0; c && c < 128 && i < menu->count; i++)
        if (menu->items[i].label && menu->items[i].hot == tolower(c)) return menu->items[i].cmd;
    return CMD_BUSY;
}

static int step_item(const Menu *menu, int item, int dir) {
    int n = menu->count;
    if (!dir) return item;
    if (item < 0) item = dir > 0 ? -1 : n;
    do item = (item + dir + n) % n;
    while (!menu->items[item].label);
    return item;
}

static int menu_keys(App *a) {
    const Menu *menu = menu_current(a);
    int down = key(KEY_DOWN) - key(KEY_UP), across = key(KEY_RIGHT) - key(KEY_LEFT);
    if (across && a->menu <= MENU_COUNT) {
        open_menu(a, a->menu - 1 + across);
        return CMD_BUSY;
    }
    a->menu_item = step_item(menu, a->menu_item, down);
    bool enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (enter && a->menu_item >= 0) return menu->items[a->menu_item].cmd;
    return menu_letter(menu);
}

void menu_popup(App *a, int kind, Vector2 at, bool keyboard) {
    a->menu = MENU_COUNT + 1 + kind;
    a->popup_at = at;
    a->menu_item = keyboard ? step_item(&POPUPS[kind], -1, 1) : -1;
}

int menu_update(App *a, const View *v) {
    static Vector2 last;
    Vector2 m = GetMousePosition();
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), moved = m.x != last.x || m.y != last.y;
    bool other = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE);
    last = m;
    if (a->about) {
        if (a->about == ABOUT_KEYS && shortcuts_scroll(a, v)) return CMD_BUSY;
        if (click || GetKeyPressed()) a->about = ABOUT_NONE;
        return CMD_BUSY;
    }
    for (int i = 0; i < MENU_COUNT; i++) {
        if (!CheckCollisionPointRec(m, menu_title_rect(v, i))) continue;
        if (click && a->menu == i + 1) a->menu = 0;
        else if (click || (a->menu && a->menu <= MENU_COUNT && moved && a->menu != i + 1)) open_menu(a, i);
        if (click) return CMD_BUSY;
    }
    if (!a->menu) return menu_opened(a) ? CMD_BUSY : CMD_NONE;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_F10)) {
        a->menu = 0;
        return CMD_BUSY;
    }
    if (other && !CheckCollisionPointRec(m, menu_box(a, v))) {
        a->menu = 0;
        return CMD_NONE;
    }

    const Menu *menu = menu_current(a);
    int cmd = CMD_BUSY;
    for (int i = 0; i < menu->count; i++) {
        if (!menu->items[i].label || !CheckCollisionPointRec(m, menu_item(a, v, i))) continue;
        if (moved) a->menu_item = i;
        if (click) cmd = menu->items[i].cmd;
    }
    if (!click) cmd = menu_keys(a);
    if (click || cmd != CMD_BUSY) a->menu = 0;
    return cmd;
}
