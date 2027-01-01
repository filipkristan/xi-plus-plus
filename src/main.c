#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "app.h"
#include "project.h"
#include "assets.h"
#include "input.h"
#include "build.h"
#include "render.h"
#include "term.h"

static void update_title(const App *a, char *title, int size) {
    char next[1024];
    const Editor *e = app_doc(a);
    snprintf(next, sizeof next, "%s%s - xi++", e->dirty ? "*" : "", e->path[0] ? e->path : "untitled");
    if (strcmp(next, title) == 0) return;
    snprintf(title, size, "%s", next);
    SetWindowTitle(title);
}

static bool should_quit(App *a) {
    if (a->quit) return true;
    if (!WindowShouldClose()) return false;
    if (!docs_dirty(a) || GetTime() < a->quit_until) return true;
    a->quit_until = GetTime() + CONFIRM_SECONDS;
    a->prompt = PROMPT_NONE;
    app_say(a, "There are unsaved changes, close the window again to discard them");
    return false;
}

int main(int argc, char **argv) {
    static App a;
    struct stat st;
    const char *path = argc > 1 ? argv[1] : NULL;
    if (path && stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        if (chdir(path) != 0) perror(path);
        path = NULL;
    }

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(1160, 780, "xi++");
    logo_window_icon();
    SetWindowMinSize(720, 440);
    SetExitKey(0);
    SetTargetFPS(60);

    a.show_files = a.show_panel = true;
    a.target_tab = -1;
    problems_clear(&a);
    settings_load(&a);
    docs_new(&a);
    if (path && docs_open(&a, path) && !app_doc(&a)->real[0]) app_say(&a, "New file");
    files_refresh(&a);

    View v;
    view_init(&v);
    render_init();
    char title[1024] = "";
    while (!should_quit(&a)) {
        view_layout(&v, &a);
        input_update(&a, &v);
        run_poll(&a);
        files_poll(&a);
        view_layout(&v, &a);
        term_update(&a, (int)((v.panel.width - 36) / v.output_cw), view_panel_rows(&a, &v));
        input_follow(&a, &v);
        update_title(&a, title, sizeof title);
        render(&a, &v);
    }

    run_stop();
    term_close();
    render_free();
    view_free(&v);
    files_free(&a);
    docs_free(&a);
    free(a.output);
    CloseWindow();
    return 0;
}
