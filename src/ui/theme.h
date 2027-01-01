#ifndef THEME_H
#define THEME_H

#include "app.h"

typedef struct {
    Color face, edit, edge, ink, dim, faint, hover, select, line, popup, accent, on_accent;
    Color red, yellow, green;
    Color syntax[8];
} Theme;

const Theme *theme_get(const App *a);

#endif
