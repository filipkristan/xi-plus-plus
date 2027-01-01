#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "editor.h"
#include "project.h"
#include "app.h"
#include "input.h"
#include "find.h"
#include "vi.h"
#include "util.h"

static bool confirm;
static int origin_x, origin_y;

static void start_find(App *a) {
    Editor *e = app_doc(a);
    origin_x = e->cx;
    origin_y = e->cy;
    if (!selection_active(e) || e->ay != e->cy) return;
    int x1, y;
    selection_range(e, &origin_x, &y, &x1, &y);
    char *text = buffer_copy_range(e, origin_x, y, x1, y);
    field_set(a, text);
    snprintf(a->find, sizeof a->find, "%s", a->input);
    free(text);
}

static void select_stem(App *a, const char *path) {
    struct stat st;
    const char *base = path_base(a->input), *dot = strrchr(base, '.');
    bool dir = stat(path, &st) == 0 && S_ISDIR(st.st_mode);
    field_select(a, (int)(base - a->input), dot && dot > base && !dir ? (int)(dot - a->input) : a->input_len);
}

void prompt_save(App *a) {
    Editor *e = app_doc(a);
    if (e->path[0]) docs_save(a, e, e->path);
    else prompt_start(a, PROMPT_SAVE);
}

void prompt_start(App *a, int kind) {
    const char *path = app_doc(a)->path;
    char dir[512];
    a->prompt = kind;
    a->message[0] = '\0';
    confirm = false;
    field_set(a, kind == PROMPT_SAVE ? path : kind == PROMPT_RENAME ? path_base(a->renaming) : "");
    if (kind == PROMPT_SAVE) select_stem(a, path);
    if (kind == PROMPT_RENAME) select_stem(a, a->renaming);
    if (kind == PROMPT_RENAME) files_expand_parent(a, a->renaming);
    if (kind == PROMPT_FIND) start_find(a);
    if (kind == PROMPT_OPEN) open_start(a);
    if (kind < PROMPT_PAIR || kind > PROMPT_FOLDER) return;
    create_folder(a, dir, sizeof dir);
    if (dir[0]) files_expand(a, dir);
}

bool prompt_inline(const App *a) {
    return a->show_files && ((a->prompt >= PROMPT_PAIR && a->prompt <= PROMPT_FOLDER) || a->prompt == PROMPT_RENAME);
}

static bool valid_name(const char *s) {
    const char *base = path_base(s);
    return s[0] != '/' && base[0] && strcmp(base, ".") != 0 && strcmp(base, "..") != 0;
}

static bool open_elsewhere(const App *a, const char *path) {
    char real[1024];
    path_real(path, real, sizeof real);
    for (int i = 0; real[0] && i < a->ndocs; i++)
        if (i != a->active && strcmp(a->docs[i]->real, real) == 0) return true;
    return false;
}

static void finish_save(App *a) {
    Editor *e = app_doc(a);
    if (!valid_name(a->input)) {
        app_say(a, "Type a file name, folders are relative to the project");
        return;
    }
    if (open_elsewhere(a, a->input)) {
        app_say(a, "%s is open in another tab", a->input);
        return;
    }
    if (!confirm && strcmp(a->input, e->path) != 0 && access(a->input, F_OK) == 0) {
        confirm = true;
        app_say(a, "%s exists, Enter again to overwrite", a->input);
        return;
    }
    if (!docs_save(a, e, a->input)) return;
    files_expand(a, a->input);
    a->prompt = PROMPT_NONE;
}

static void finish_open(App *a) {
    if (!a->input[0]) return;
    struct stat st;
    bool exists = stat(a->input, &st) == 0;
    if (exists && !S_ISREG(st.st_mode)) {
        app_say(a, "%s is not a file", a->input);
        return;
    }
    if (!confirm && !exists) {
        confirm = true;
        app_say(a, "%s doesn't exist, Enter again to create it", a->input);
        return;
    }
    FILE *f = exists ? NULL : fopen(a->input, "wb");
    if (!exists && !f) {
        confirm = false;
        app_say(a, "Could not create %s", a->input);
        return;
    }
    if (f) fclose(f);
    a->prompt = PROMPT_NONE;
    if (docs_open(a, a->input)) app_say(a, "%s %s", exists ? "Opened" : "Created", a->input);
    files_refresh(a);
}

static void finish_goto(App *a) {
    Editor *e = app_doc(a);
    int line = atoi(a->input);
    if (line < 1) {
        app_say(a, "Type a line number");
        return;
    }
    e->cy = line < e->nlines ? line - 1 : e->nlines - 1;
    e->cx = e->want_cx = line_indent(&e->lines[e->cy]);
    e->selecting = false;
    a->message[0] = '\0';
    a->prompt = PROMPT_NONE;
}

static void find_typed(App *a) {
    Editor *e = app_doc(a);
    e->cx = e->want_cx = origin_x;
    e->cy = origin_y;
    e->selecting = false;
    a->message[0] = '\0';
    snprintf(a->find, sizeof a->find, "%s", a->input);
    if (a->input[0] && !find_from(a, origin_x, origin_y, true)) app_say(a, "Not found: %s", a->find);
}

static void finish_rename(App *a) {
    char dest[1100];
    const char *slash = strrchr(a->renaming, '/');
    if (strchr(a->input, '/') || !slash || !a->input[0]) snprintf(dest, sizeof dest, "%s", a->input);
    else snprintf(dest, sizeof dest, "%.*s/%s", (int)(slash - a->renaming), a->renaming, a->input);
    if (files_rename(a, a->renaming, dest)) a->prompt = PROMPT_NONE;
}

static void finish(App *a) {
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    switch (a->prompt) {
    case PROMPT_SAVE: finish_save(a); break;
    case PROMPT_OPEN: if (!open_pick(a)) finish_open(a); break;
    case PROMPT_GOTO: finish_goto(a); break;
    case PROMPT_PAIR: if (create_pair(a, a->input)) a->prompt = PROMPT_NONE, a->focus = FOCUS_TEXT; break;
    case PROMPT_FILE: if (create_file(a, a->input)) a->prompt = PROMPT_NONE, a->focus = FOCUS_TEXT; break;
    case PROMPT_FOLDER: if (create_dir(a, a->input)) a->prompt = PROMPT_NONE; break;
    case PROMPT_RENAME: finish_rename(a); break;
    case PROMPT_DELETE:
        a->prompt = PROMPT_NONE;
        files_delete(a);
        break;
    case PROMPT_FIND:
        if (a->vi) a->prompt = PROMPT_NONE;
        if (a->find[0] && (!a->vi || !a->input[0])) find_step(a, !shift);
        if (a->vi) vi_searched(a);
        break;
    case PROMPT_COMMAND:
        a->prompt = PROMPT_NONE;
        vi_command(a, a->input);
        break;
    }
}

void prompt_update(App *a) {
    bool changed = a->prompt != PROMPT_DELETE && field_update(a);
    if (changed) confirm = false;
    if (changed && a->prompt == PROMPT_FIND) find_typed(a);
    if (a->prompt == PROMPT_OPEN) open_keys(a, changed);
    if (IsKeyPressed(KEY_ESCAPE)) {
        a->prompt = PROMPT_NONE;
        a->message[0] = '\0';
    } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        finish(a);
    }
}

void prompt_away(App *a) {
    if (prompt_inline(a) && a->input[0]) finish(a);
    else a->message[0] = '\0';
    a->prompt = PROMPT_NONE;
}

static int labelled(char *out, int size, const char *label, const App *a, const char *after) {
    int n = snprintf(out, size, "%s", label);
    snprintf(out + (n < size ? n : size - 1), size - (n < size ? n : size - 1), "%s%s", a->input, after);
    return n;
}

int prompt_text(const App *a, bool boxed, char *out, int size) {
    static const char *LABELS[] = {"New C pair", "New file", "New folder"};
    char label[1200], after[1100];
    snprintf(after, sizeof after, "   %s", a->message);
    if (a->prompt == PROMPT_DELETE) {
        snprintf(out, size, "%s   Enter to delete, Esc to cancel", a->message);
        return -1;
    }
    if (a->prompt == PROMPT_GOTO) return labelled(out, size, "Go to line: ", a, after);
    if (a->prompt == PROMPT_COMMAND) return labelled(out, size, ":", a, "");
    if (a->prompt >= PROMPT_PAIR && a->prompt <= PROMPT_FOLDER) {
        char dir[512];
        create_folder(a, dir, sizeof dir);
        if (boxed) {
            snprintf(out, size, "%s in %s   Enter to create, Esc to cancel   %s", LABELS[a->prompt - PROMPT_PAIR],
                     dir[0] ? dir : "the project folder", a->message);
            return -1;
        }
        snprintf(label, sizeof label, "%s: %s", LABELS[a->prompt - PROMPT_PAIR], dir);
        if (a->prompt == PROMPT_PAIR) snprintf(after, sizeof after, "  (.c and .h)   %s", a->message);
        return labelled(out, size, label, a, after);
    }
    if (a->prompt == PROMPT_RENAME && boxed) {
        snprintf(out, size, "Rename %s   Enter to rename, Esc to cancel   %s", a->renaming, a->message);
        return -1;
    }
    if (a->prompt == PROMPT_RENAME) snprintf(label, sizeof label, "Rename %s to: ", a->renaming);
    else if (a->prompt == PROMPT_OPEN) snprintf(label, sizeof label, "Open: ");
    else snprintf(label, sizeof label, "Save as: %s/", a->root);
    return labelled(out, size, label, a, after);
}
