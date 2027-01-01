#ifndef VI_H
#define VI_H

#include "app.h"
#include "lang.h"
#include "view.h"

enum { VI_NORMAL, VI_INSERT, VI_VISUAL, VI_LINES };

void vi_toggle(App *a);
void vi_sync(App *a);
bool vi_keys(App *a, const View *v);
void vi_record(App *a, const char *s, int n);
void vi_searched(App *a);
void vi_command(App *a, const char *text);
const char *vi_mode_name(const App *a);

#endif
