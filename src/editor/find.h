#ifndef FIND_H
#define FIND_H

#include "app.h"

bool find_from(App *a, int x, int y, bool forward);
void find_step(App *a, bool forward);

#endif
