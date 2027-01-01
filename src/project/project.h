#ifndef PROJECT_H
#define PROJECT_H

#include "app.h"

void files_refresh(App *a);
void files_poll(App *a);
void files_expand(App *a, const char *path);
void files_expand_parent(App *a, const char *path);
void files_partner(const char *path, char *out, int size);
void files_moved(const char *from, const char *to);
void files_click(App *a, int row);
void files_collapse(App *a);
int files_find(const App *a, const char *path);
void files_free(App *a);

void create_folder(const App *a, char *out, int size);
bool create_pair(App *a, const char *name);
bool create_file(App *a, const char *name);
bool create_dir(App *a, const char *name);

bool files_rename(App *a, const char *from, const char *to);
bool files_move(App *a, const char *from, const char *dir);

void files_delete_ask(App *a, const char *path);
bool files_delete(App *a);

typedef struct {
    const char *from, *to;
} Move;

int includes_fix(App *a, const Move *moves, int count);

#define RETEXT_LINE 1024

typedef bool (*LineFix)(const char *line, int len, char *out, int size, void *ctx);

bool retext(App *a, const char *path, LineFix fix, void *ctx);

#define QUICK_SHOWN 10

void quick_scan(void);
void quick_filter(const char *query);
int quick_count(void);
const char *quick_result(int i);
void quick_free(void);

#endif
