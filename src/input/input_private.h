#ifndef INPUT_PRIVATE_H
#define INPUT_PRIVATE_H

#include "editor.h"
#include "lang.h"
#include "app.h"
#include "project.h"
#include "find.h"
#include "input.h"
#include "menu.h"
#include "build.h"
#include "term.h"
#include "vi.h"
#include "util.h"

void input_show_panel(App *a, int panel);
void input_command(App *a, int cmd);
int input_zoom(bool ctrl);
int input_shortcut(bool ctrl, bool shift, bool alt);
void input_mouse(Editor *e, const View *v, bool shift);
void input_point(Editor *e, const View *v, Vector2 m);
void clicks_press(Editor *e, bool shift);
void clicks_drag(Editor *e);
void input_wheel(App *a, const View *v);
int input_click_chrome(App *a, const View *v);
bool input_resize_panel(App *a, const View *v);
void input_edit(App *a, const View *v, int cmd);
void drag_folder(const App *a, const char *path, char *out, int size);
void drag_press(App *a, int row);
bool drag_update(App *a, const View *v);

#endif
