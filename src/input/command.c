#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "check_flags.h"
#include "input.h"
#include "project.h"
#include "build.h"
#include "input_private.h"

static void start_rename(App *a) {
    struct stat st;
    const char *path = context_target(a);
    if (!path[0] || strcmp(path, ".") == 0 || lstat(path, &st) != 0) {
        app_say(a, "Pick a file or folder in the file list to rename");
        return;
    }
    snprintf(a->renaming, sizeof a->renaming, "%s", path);
    prompt_start(a, PROMPT_RENAME);
}

static void toggle_builder(App *a) {
    char dir[600];
    int kind = builder_detect(a, dir, sizeof dir);
    if (!kind) {
        app_say(a, "No Makefile, CMakeLists.txt, meson.build, build.ninja, configure or build.sh found, so Run builds the current file");
        return;
    }
    a->single_file = !a->single_file;
    settings_save(a);
    app_say(a, "Run now builds %s", a->single_file ? "just the current file" : builder_name(kind));
}

void input_show_panel(App *a, int panel) {
    a->show_panel = true;
    a->panel = panel;
    a->panel_top = 0;
    a->typing = panel == PANEL_TERMINAL;
}

static void zoom(App *a, int size) {
    a->font_size = clamp(size, FONT_SIZE_MIN, FONT_SIZE_MAX);
    app_doc(a)->seen_rows = 0;
    settings_save(a);
    app_say(a, "Text size %d%s", a->font_size, a->font_size == FONT_SIZE ? " (default)" : "");
}

static void toggle_check(App *a, const CheckSetting *check) {
    a->checks ^= check->flag;
    settings_save(a);
    app_say(a, "%s %s", check->what, a->checks & check->flag ? "on" : "off");
}

static void run_command(App *a, Editor *e, const Language *lang, int cmd) {
    if (cmd >= CMD_CHECK_LEAKS && cmd <= CMD_SANITIZE) toggle_check(a, &CHECK_SETTINGS[cmd - CMD_CHECK_LEAKS]);
    switch (cmd) {
    case CMD_NEW: docs_new(a); break;
    case CMD_NEW_FILE: prompt_start(a, PROMPT_FILE); break;
    case CMD_NEW_FOLDER: prompt_start(a, PROMPT_FOLDER); break;
    case CMD_DELETE: files_delete_ask(a, context_target(a)); break;
    case CMD_RENAME: start_rename(a); break;
    case CMD_CREATE: prompt_start(a, PROMPT_PAIR); break;
    case CMD_PAIR: prompt_start(a, PROMPT_PAIR); break;
    case CMD_OPEN: prompt_start(a, PROMPT_OPEN); break;
    case CMD_SAVE: prompt_save(a); break;
    case CMD_SAVE_AS: prompt_start(a, PROMPT_SAVE); break;
    case CMD_CLOSE: docs_close(a, a->active); break;
    case CMD_UNDO: undo_undo(e); break;
    case CMD_REDO: undo_redo(e); break;
    case CMD_CUT: selection_cut(e); break;
    case CMD_COPY: selection_copy(e); break;
    case CMD_PASTE: selection_paste(e); break;
    case CMD_COMMENT: if (lang) edit_toggle_comment(e); break;
    case CMD_INDENT: edit_indent(e); break;
    case CMD_UNINDENT: edit_unindent(e); break;
    case CMD_DUPLICATE: edit_duplicate(e); break;
    case CMD_LINE_UP: edit_move_lines(e, -1); break;
    case CMD_LINE_DOWN: edit_move_lines(e, 1); break;
    case CMD_FIND: prompt_start(a, PROMPT_FIND); break;
    case CMD_FIND_NEXT:
    case CMD_FIND_PREV:
        if (a->find[0]) find_step(a, cmd == CMD_FIND_NEXT);
        else prompt_start(a, PROMPT_FIND);
        break;
    case CMD_GOTO: prompt_start(a, PROMPT_GOTO); break;
    case CMD_THEME:
        a->dark = !a->dark;
        settings_save(a);
        break;
    case CMD_VI: vi_toggle(a); break;
    case CMD_C_STD:
        a->c_std = (a->c_std + 1) % C_STANDARD_COUNT;
        settings_save(a);
        app_say(a, "C programs now build as %s (-std=%s)", C_STANDARDS[a->c_std].label, C_STANDARDS[a->c_std].flag);
        break;
    case CMD_FILES: a->show_files = !a->show_files; break;
    case CMD_PANEL: a->show_panel = !a->show_panel; break;
    case CMD_ERRORS: input_show_panel(a, PANEL_ERRORS); break;
    case CMD_OUTPUT: input_show_panel(a, PANEL_OUTPUT); break;
    case CMD_TERMINAL:
        if (a->typing) a->show_panel = a->typing = false;
        else input_show_panel(a, PANEL_TERMINAL);
        break;
    case CMD_NEXT_AREA: focus_step(a, 1); break;
    case CMD_NEXT_TAB: docs_step(a, 1); break;
    case CMD_PREV_TAB: docs_step(a, -1); break;
    case CMD_RUN: run_start(a); break;
    case CMD_BUILD: run_build(a); break;
    case CMD_BUILDER: toggle_builder(a); break;
    case CMD_STOP: run_cancel(a); break;
    case CMD_NEXT_PROBLEM: problems_step(a, 1); break;
    case CMD_PREV_PROBLEM: problems_step(a, -1); break;
    case CMD_ZOOM_IN: zoom(a, a->font_size + FONT_SIZE_STEP); break;
    case CMD_ZOOM_OUT: zoom(a, a->font_size - FONT_SIZE_STEP); break;
    case CMD_ZOOM_RESET: zoom(a, FONT_SIZE); break;
    case CMD_KEYS:
        a->about = ABOUT_KEYS;
        a->about_top = 0;
        break;
    case CMD_ABOUT: a->about = ABOUT_APP; break;
    }
}

void input_command(App *a, int cmd) {
    Editor *e = app_doc(a);
    const Language *lang = lang_for_path(e->path);
    if (cmd <= CMD_BUSY) return;
    if (!context_command(a, cmd)) run_command(a, e, lang, cmd);
    context_clear(a);
}

int input_zoom(bool ctrl) {
    if (IsKeyPressed(KEY_F1)) return CMD_KEYS;
    if (!ctrl) return CMD_NONE;
    if (key(KEY_EQUAL) || key(KEY_KP_ADD)) return CMD_ZOOM_IN;
    if (key(KEY_MINUS) || key(KEY_KP_SUBTRACT)) return CMD_ZOOM_OUT;
    return IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0) ? CMD_ZOOM_RESET : CMD_NONE;
}

int input_shortcut(bool ctrl, bool shift, bool alt) {
    int zoomed = input_zoom(ctrl);
    if (zoomed) return zoomed;
    if (IsKeyPressed(KEY_F2)) return CMD_VI;
    if (IsKeyPressed(KEY_F5)) return shift ? CMD_STOP : CMD_RUN;
    if (IsKeyPressed(KEY_F7)) return CMD_BUILD;
    if (key(KEY_F3)) return shift ? CMD_FIND_PREV : CMD_FIND_NEXT;
    if (key(KEY_F8)) return shift ? CMD_PREV_PROBLEM : CMD_NEXT_PROBLEM;
    if (alt && key(KEY_UP)) return CMD_LINE_UP;
    if (alt && key(KEY_DOWN)) return CMD_LINE_DOWN;
    if (!ctrl) return CMD_NONE;
    if (IsKeyPressed(KEY_GRAVE)) return CMD_TERMINAL;
    if (key(KEY_TAB)) return shift ? CMD_PREV_TAB : CMD_NEXT_TAB;
    if (IsKeyPressed(KEY_N)) return shift ? CMD_CREATE : CMD_NEW;
    if (IsKeyPressed(KEY_W)) return CMD_CLOSE;
    if (IsKeyPressed(KEY_S)) return shift ? CMD_SAVE_AS : CMD_SAVE;
    if (IsKeyPressed(KEY_O)) return CMD_OPEN;
    if (IsKeyPressed(KEY_C)) return CMD_COPY;
    if (IsKeyPressed(KEY_X)) return CMD_CUT;
    if (key(KEY_V)) return CMD_PASTE;
    if (key(KEY_Z)) return shift ? CMD_REDO : CMD_UNDO;
    if (key(KEY_Y)) return CMD_REDO;
    if (IsKeyPressed(KEY_F)) return CMD_FIND;
    if (IsKeyPressed(KEY_G)) return CMD_GOTO;
    if (key(KEY_D)) return CMD_DUPLICATE;
    if (IsKeyPressed(KEY_SLASH) || IsKeyPressed(KEY_KP_DIVIDE)) return CMD_COMMENT;
    return CMD_NONE;
}
