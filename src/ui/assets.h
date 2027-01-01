#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"

Font font_load(bool bold, int size);

void icon_draw(int cmd, float x, float y, Color color);
void icon_cross(float x, float y, float r, Color color);
void icon_arrow(float x, float y, bool open, Color color);

void logo_window_icon(void);

#endif
