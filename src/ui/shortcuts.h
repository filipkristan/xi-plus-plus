#ifndef SHORTCUTS_H
#define SHORTCUTS_H

#include "app.h"
#include "view.h"

#define SHORTCUT_GROUPS 8
#define SHORTCUT_WIDTH 356
#define SHORTCUT_ROW 24
#define SHORTCUT_HEADER 58

typedef struct {
    const char *keys, *does;
} Shortcut;

typedef struct {
    const char *name;
    const Shortcut *items;
    int count;
} ShortcutGroup;

extern const ShortcutGroup SHORTCUTS[SHORTCUT_GROUPS];

int shortcuts_place(const View *v, int group, int *column);
Rectangle shortcuts_box(const View *v);
int shortcuts_most(const View *v);
bool shortcuts_scroll(App *a, const View *v);

#endif
