#ifndef RENDER_H
#define RENDER_H

#include "app.h"
#include "view.h"

void render_init(void);
void render(const App *a, const View *v);
void render_free(void);

#endif
