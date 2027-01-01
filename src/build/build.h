#ifndef BUILD_H
#define BUILD_H

#include <time.h>
#include "app.h"

void problems_clear(App *a);
void problems_load(App *a, const char *log, const char *base);
bool problems_add(App *a, const Problem *p);
void problems_count(const App *a, int *errors, int *warnings);
void problems_goto(App *a, int i);
void problems_step(App *a, int dir);
int problems_at(const App *a, const char *real, int line);

void run_start(App *a);
void run_build(App *a);
void run_poll(App *a);
void run_cancel(App *a);
void run_stop(void);

enum { BUILDER_NONE, BUILDER_MAKE, BUILDER_CMAKE, BUILDER_MESON, BUILDER_NINJA, BUILDER_CONFIGURE, BUILDER_SCRIPT };

int builder_detect(const App *a, char *dir, int size);
const char *builder_name(int kind);
void builder_command(int kind, const char *dir, char *cmd, int size, char *base, int base_size);
bool builder_program(const char *dir, time_t since, char *out, int size);

#endif
