#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "input.h"
#include "input_private.h"
#include "menu.h"
#include "project.h"

const char *context_target(const App *a) {
    if (a->target_tab >= 0 && a->target_tab < a->ndocs) return a->docs[a->target_tab]->path;
    if (a->target[0]) return a->target;
    if (a->focus == FOCUS_FILES && a->focus_item >= 0 && a->focus_item < a->nentries)
        return a->entries[a->focus_item].path;
    return a->selected[0] && a->selected_doc == app_doc(a)->id ? a->selected : app_doc(a)->path;
}

void context_clear(App *a) {
    a->target[0] = '\0';
    a->target_tab = -1;
}

static void aim_new(App *a) {
    struct stat st;
    char dir[512];
    if (!a->target[0] || a->target_tab >= 0) return;
    snprintf(dir, sizeof dir, "%s", a->target);
    if (stat(dir, &st) == 0 && !S_ISDIR(st.st_mode)) {
        char *slash = strrchr(dir, '/');
        if (slash) *slash = '\0';
        else snprintf(dir, sizeof dir, ".");
    }
    snprintf(a->selected, sizeof a->selected, "%s", dir);
    a->selected_doc = app_doc(a)->id;
}

static void copy_path(App *a, bool relative) {
    const char *path = context_target(a);
    char text[1600];
    bool root = strcmp(path, ".") == 0;
    if (!path[0]) {
        app_say(a, "This file isn't saved yet, so it has no path");
        return;
    }
    if (relative || path[0] == '/') snprintf(text, sizeof text, "%s", path);
    else snprintf(text, sizeof text, "%s%s%s", a->root, root ? "" : "/", root ? "" : path);
    SetClipboardText(text);
    app_say(a, "Copied %s", text);
}

static void close_tabs(App *a, int keep) {
    const Editor *kept = keep >= 0 ? a->docs[keep] : NULL;
    int dirty = 0;
    for (int i = a->ndocs - 1; i >= 0; i--) {
        if (a->docs[i] == kept) continue;
        if (a->docs[i]->dirty) dirty++;
        else docs_close(a, i);
    }
    for (int i = 0; kept && i < a->ndocs; i++)
        if (a->docs[i] == kept) a->active = i;
    if (dirty) app_say(a, "Kept %d tab%s with unsaved changes open", dirty, plural(dirty));
}

static void reveal(App *a) {
    const char *path = context_target(a);
    files_expand_parent(a, path);
    int row = path[0] ? files_find(a, path) : -1;
    if (row < 0) {
        app_say(a, "%s isn't in the project folder", path[0] ? path : "This file");
        return;
    }
    a->show_files = true;
    a->focus = FOCUS_FILES;
    a->focus_item = row;
    a->files_top = row > 3 ? row - 3 : 0;
}

static void cut_paste(App *a, bool cut) {
    const char *path = context_target(a);
    char dir[512];
    if (cut && (!path[0] || strcmp(path, ".") == 0 || files_find(a, path) < 0)) {
        app_say(a, "Pick a file or folder in the file list to cut");
    } else if (cut) {
        snprintf(a->cut, sizeof a->cut, "%s", path);
        app_say(a, "Cut %s, paste it into a folder to move it there", path);
    } else if (!a->cut[0]) {
        app_say(a, "Cut a file or folder first, then paste it into a folder");
    } else {
        drag_folder(a, path, dir, sizeof dir);
        if (files_move(a, a->cut, dir)) a->cut[0] = '\0';
    }
}

static void open_entry(App *a) {
    int row = files_find(a, context_target(a));
    if (row >= 0) files_click(a, row);
}

bool context_command(App *a, int cmd) {
    switch (cmd) {
    case CMD_NEW_FILE:
    case CMD_NEW_FOLDER:
    case CMD_PAIR: aim_new(a); return false;
    case CMD_NEW_MENU: {
        Rectangle r = view_tool(0);
        menu_popup(a, POPUP_NEW, (Vector2){r.x, r.y + r.height + 4}, !IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
        return true;
    }
    case CMD_OPEN_ENTRY: open_entry(a); return true;
    case CMD_COPY_PATH:
    case CMD_COPY_RELATIVE: copy_path(a, cmd == CMD_COPY_RELATIVE); return true;
    case CMD_COLLAPSE: files_collapse(a); return true;
    case CMD_REFRESH: files_refresh(a); return true;
    case CMD_REVEAL: reveal(a); return true;
    case CMD_CLOSE:
        if (a->target_tab < 0 || a->target_tab >= a->ndocs) return false;
        docs_close(a, a->target_tab);
        return true;
    case CMD_CLOSE_OTHERS: close_tabs(a, a->target_tab >= 0 ? a->target_tab : a->active); return true;
    case CMD_CLOSE_ALL: close_tabs(a, -1); return true;
    case CMD_SELECT_ALL: selection_all(app_doc(a)); return true;
    case CMD_CUT:
    case CMD_PASTE:
        if (a->target_tab >= 0 || (!a->target[0] && a->focus != FOCUS_FILES)) return false;
        cut_paste(a, cmd == CMD_CUT);
        return true;
    }
    return false;
}

static int tab_at(const App *a, const View *v, Vector2 m) {
    for (int i = 0; CheckCollisionPointRec(m, v->tabs) && i < a->ndocs; i++)
        if (CheckCollisionPointRec(m, view_tab(a, v, i))) return i;
    return -1;
}

static void aim_entry(App *a, int row, int *kind) {
    const Entry *entry = &a->entries[row];
    snprintf(a->target, sizeof a->target, "%s", entry->path);
    *kind = entry->dir ? POPUP_FOLDER : POPUP_FILE;
}

int context_click(App *a, const View *v) {
    Vector2 m = GetMousePosition();
    int kind = -1, row, tab = tab_at(a, v, m);
    if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) && tab >= 0) {
        docs_close(a, tab);
        return CMD_BUSY;
    }
    if (!IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) return CMD_NONE;
    context_clear(a);
    if (a->show_files && CheckCollisionPointRec(m, v->files) && m.y >= v->files.y + FILES_HEADER) {
        a->focus = FOCUS_FILES;
        if ((row = view_file_at(a, v, m)) >= 0) {
            a->focus_item = row;
            aim_entry(a, row, &kind);
        } else {
            snprintf(a->target, sizeof a->target, ".");
            kind = POPUP_EMPTY;
        }
    } else if (tab >= 0) {
        a->target_tab = tab;
        kind = POPUP_TAB;
    } else if (CheckCollisionPointRec(m, v->text)) {
        a->focus = FOCUS_TEXT;
        input_point(app_doc(a), v, m);
        kind = POPUP_EDIT;
    }
    if (kind < 0) return CMD_NONE;
    menu_popup(a, kind, m, false);
    return CMD_BUSY;
}

bool context_keys(App *a, const View *v) {
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (!IsKeyPressed(KEY_MENU) && !(shift && IsKeyPressed(KEY_F10))) return false;
    const Editor *e = app_doc(a);
    int kind = POPUP_EDIT;
    Vector2 at = {v->text.x + v->gutter + (e->cx - e->left) * v->cw, v->text.y + (e->cy - e->top + 1) * v->lh};
    context_clear(a);
    if (a->focus == FOCUS_FILES && a->focus_item >= 0 && a->focus_item < a->nentries) {
        Rectangle r = view_file(a, v, a->focus_item);
        aim_entry(a, a->focus_item, &kind);
        at = (Vector2){r.x + 24, r.y + r.height};
    } else if (a->focus == FOCUS_FILES) {
        snprintf(a->target, sizeof a->target, ".");
        kind = POPUP_EMPTY;
        at = (Vector2){v->files.x + 8, v->files.y + FILES_HEADER};
    } else if (a->focus == FOCUS_TABS) {
        Rectangle r = view_tab(a, v, a->active);
        a->target_tab = a->active;
        kind = POPUP_TAB;
        at = (Vector2){r.x, r.y + r.height};
    }
    menu_popup(a, kind, at, true);
    return true;
}
