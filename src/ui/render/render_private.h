#ifndef RENDER_PRIVATE_H
#define RENDER_PRIVATE_H
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "menu.h"
#include "editor.h"
#include "build.h"
#include "input.h"
#include "project.h"
#include "render.h"
#include "shortcuts.h"
#include "lang.h"
#include "term.h"
#include "theme.h"
#include "vi.h"

#define RADIUS 6
#define BATCH_BUFFERS 48
#define BATCH_QUADS 4096

extern const Theme *theme;

void ui_text(Font font, const char *s, float x, float ui_middle, Color color);
void ui_text_right(const View *v, const char *s, float right, float ui_middle, Color color);
float ui_middle(Rectangle r);
void ui_rounded(Rectangle r, float radius, Color color);
void ui_bordered(Rectangle r, float radius, Color fill, Color edge);
void ui_rule(float x, float y, float w, float h);
void ui_ring(Rectangle r);
void ui_outline(Rectangle r, Color color);
void ui_selection(const App *a, const View *v, float x, float mid);
void ui_caret(const App *a, const View *v, float x, float mid);
void ui_underline(const View *v, const char *s, char hot, float x, float ui_middle);
void ui_clip(Rectangle r);
bool ui_hovers(const App *a, Rectangle r);
Rectangle ui_focus_rect(Rectangle r);
Color ui_problem_color(int kind);
Color ui_mode_color(const App *a);
void draw_text(const App *a, const View *v);
void draw_text_free(void);
void draw_completion(const App *a, const View *v);
void draw_tools(const App *a, const View *v);
void draw_files(const App *a, const View *v);
void draw_drag(const App *a, const View *v);
void draw_tabs(const App *a, const View *v);
void draw_panel(const App *a, const View *v);
void draw_status(const App *a, const View *v);
void draw_menu(const App *a, const View *v);
void draw_about(const App *a, const View *v);
void draw_shortcuts(const App *a, const View *v);
bool ui_deleting(const App *a, const char *path);
void draw_inline(const App *a, const View *v);
void draw_quick(const App *a, const View *v);
void draw_tooltip(const App *a, const View *v);

#endif
