#ifndef MENU_H
#define MENU_H

#include <stddef.h>
#include "app.h"
#include "view.h"

enum {
    CMD_NONE, CMD_BUSY,
    CMD_NEW, CMD_NEW_MENU, CMD_NEW_FILE, CMD_NEW_FOLDER, CMD_DELETE, CMD_CREATE, CMD_PAIR, CMD_OPEN, CMD_SAVE, CMD_SAVE_AS,
    CMD_RENAME, CMD_CLOSE, CMD_CLOSE_OTHERS, CMD_CLOSE_ALL,
    CMD_OPEN_ENTRY, CMD_COPY_PATH, CMD_COPY_RELATIVE, CMD_COLLAPSE, CMD_REFRESH, CMD_REVEAL, CMD_SELECT_ALL,
    CMD_UNDO, CMD_REDO, CMD_CUT, CMD_COPY, CMD_PASTE,
    CMD_COMMENT, CMD_INDENT, CMD_UNINDENT, CMD_DUPLICATE, CMD_LINE_UP, CMD_LINE_DOWN,
    CMD_FIND, CMD_FIND_NEXT, CMD_FIND_PREV, CMD_GOTO,
    CMD_THEME, CMD_VI, CMD_FILES, CMD_PANEL, CMD_ERRORS, CMD_OUTPUT, CMD_TERMINAL, CMD_NEXT_AREA, CMD_NEXT_TAB, CMD_PREV_TAB,
    CMD_RUN, CMD_BUILD, CMD_BUILDER, CMD_STOP, CMD_C_STD, CMD_CHECK_LEAKS, CMD_CHECK_UNINIT, CMD_CHECK_VARS, CMD_CHECK_FUNCS,
    CMD_CHECK_FREES, CMD_CHECK_NULLS, CMD_CHECK_LOCALS, CMD_CHECK_STRINGS, CMD_CHECK_ASSIGN, CMD_SANITIZE, CMD_NEXT_PROBLEM, CMD_PREV_PROBLEM,
    CMD_ZOOM_IN, CMD_ZOOM_OUT, CMD_ZOOM_RESET, CMD_KEYS, CMD_ABOUT,
};

typedef struct {
    const char *label, *keys;
    int cmd;
    char hot;
} MenuItem;

typedef struct {
    const char *name;
    const MenuItem *items;
    int count;
    char hot;
} Menu;

#define MENU_COUNT 7
extern const Menu MENUS[MENU_COUNT];

#define SEPARATOR {NULL, "", CMD_NONE, 0}

enum { POPUP_NEW, POPUP_ADD, POPUP_FOLDER, POPUP_FILE, POPUP_EMPTY, POPUP_TAB, POPUP_EDIT, POPUP_COUNT };
extern const Menu POPUPS[POPUP_COUNT];

Rectangle menu_title_rect(const View *v, int menu);
const Menu *menu_current(const App *a);
Rectangle menu_box(const App *a, const View *v);
Rectangle menu_item(const App *a, const View *v, int item);
bool menu_checked(const App *a, int cmd);
const char *menu_hint(const App *a, const MenuItem *item);
void menu_popup(App *a, int kind, Vector2 at, bool keyboard);
int menu_update(App *a, const View *v);

#endif
