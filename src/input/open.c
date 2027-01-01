#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>
#include "app.h"
#include "project.h"
#include "input.h"
#include "util.h"

void open_start(App *a) {
    quick_scan();
    a->quick_item = 0;
}

void open_keys(App *a, bool changed) {
    int n = quick_count(), down = key(KEY_DOWN) - key(KEY_UP);
    if (changed) {
        quick_filter(a->input);
        a->quick_item = 0;
    }
    if (down && n) a->quick_item = (a->quick_item + down + n) % n;
}

bool open_pick(App *a) {
    struct stat st;
    char path[512];
    if (!quick_count() || (a->input[0] && stat(a->input, &st) == 0)) return false;
    snprintf(path, sizeof path, "%s", quick_result(a->quick_item));
    a->prompt = PROMPT_NONE;
    a->focus = FOCUS_TEXT;
    if (docs_open(a, path)) app_say(a, "Opened %s", path);
    quick_free();
    return true;
}

bool open_click(App *a, const View *v) {
    Vector2 m = GetMousePosition();
    for (int i = 0; i < quick_count(); i++) {
        if (!CheckCollisionPointRec(m, view_quick_row(v, quick_count(), i))) continue;
        a->quick_item = i;
        return open_pick(a);
    }
    return false;
}
