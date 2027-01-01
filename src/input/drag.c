#include <math.h>
#include <stdio.h>
#include <string.h>
#include "input_private.h"
#include "project.h"

#define DRAG_START 6

static char pressed[512];
static Vector2 start;

void drag_folder(const App *a, const char *path, char *out, int size) {
    int row = files_find(a, path);
    const char *slash = strrchr(path, '/');
    if (strcmp(path, ".") == 0 || (row >= 0 && a->entries[row].dir)) snprintf(out, size, "%s", path);
    else if (slash) snprintf(out, size, "%.*s", (int)(slash - path), path);
    else snprintf(out, size, ".");
}

static bool fits(const char *from, const char *dir) {
    char parent[512];
    size_t n = strlen(from);
    const char *slash = strrchr(from, '/');
    snprintf(parent, sizeof parent, "%.*s", slash ? (int)(slash - from) : 1, slash ? from : ".");
    bool inside = strncmp(dir, from, n) == 0 && (dir[n] == '\0' || dir[n] == '/');
    return strcmp(parent, dir) != 0 && !inside;
}

static void aim(App *a, const View *v, Vector2 m) {
    a->drop[0] = '\0';
    if (!a->show_files || !CheckCollisionPointRec(m, v->files)) return;
    int row = m.y >= v->files.y + FILES_HEADER ? view_file_at(a, v, m) : -1;
    drag_folder(a, row >= 0 ? a->entries[row].path : ".", a->drop, sizeof a->drop);
    if (!fits(a->dragging, a->drop)) a->drop[0] = '\0';
}

void drag_press(App *a, int row) {
    if (row < 0 || row >= a->nentries) return;
    snprintf(pressed, sizeof pressed, "%s", a->entries[row].path);
    start = GetMousePosition();
    a->dragging[0] = a->drop[0] = '\0';
}

bool drag_update(App *a, const View *v) {
    if (!pressed[0]) return false;
    Vector2 m = GetMousePosition();
    if (!a->dragging[0] && (fabsf(m.x - start.x) > DRAG_START || fabsf(m.y - start.y) > DRAG_START))
        snprintf(a->dragging, sizeof a->dragging, "%s", pressed);
    if (a->dragging[0]) aim(a, v, m);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return a->dragging[0] != '\0';
    char from[512], dir[512];
    snprintf(from, sizeof from, "%s", pressed);
    snprintf(dir, sizeof dir, "%s", a->drop);
    bool dragged = a->dragging[0] != '\0';
    pressed[0] = a->dragging[0] = a->drop[0] = '\0';
    if (!dragged) files_click(a, files_find(a, from));
    else if (dir[0]) files_move(a, from, dir);
    return true;
}
