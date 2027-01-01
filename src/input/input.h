#ifndef INPUT_H
#define INPUT_H

#include "app.h"
#include "view.h"

void input_update(App *a, const View *v);
void input_follow(App *a, const View *v);

void prompt_start(App *a, int kind);
void prompt_save(App *a);
void prompt_update(App *a);
void prompt_away(App *a);
bool prompt_inline(const App *a);
int prompt_text(const App *a, bool boxed, char *out, int size);

void field_set(App *a, const char *s);
void field_select(App *a, int from, int to);
bool field_update(App *a);

void focus_step(App *a, int dir);
int focus_keys(App *a, const View *v);

void open_start(App *a);
void open_keys(App *a, bool changed);
bool open_pick(App *a);
bool open_click(App *a, const View *v);

const char *context_target(const App *a);
bool context_command(App *a, int cmd);
int context_click(App *a, const View *v);
bool context_keys(App *a, const View *v);
void context_clear(App *a);

#endif
