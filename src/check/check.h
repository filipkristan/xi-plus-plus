#ifndef CHECK_H
#define CHECK_H

#include "app.h"
#include "check_flags.h"

void check_reset(int which);
void check_file(const char *path);
void check_dir(const char *dir);
void check_finish(void);
int check_count(void);
int check_files(void);
void check_report(App *a);

#define SANITIZE_FLAGS " -fsanitize=address,undefined -fno-omit-frame-pointer"

int sanitize_report(App *a, const char *text);

#endif
