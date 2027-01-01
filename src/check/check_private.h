#ifndef CHECK_PRIVATE_H
#define CHECK_PRIVATE_H

#include <stdbool.h>
#include "check_flags.h"

typedef struct {
    int at;
    char text[200];
} Finding;

typedef struct {
    Finding *items;
    int count, max, flags;
    const char *macros;
} Findings;

typedef void (*CheckScan)(const char *s, int b, int e, Findings *f);

void check_strip(char *s, int n, bool keep_preprocessor);
bool check_macro(const Findings *f, const char *name, int len);
bool check_word(char c);
int check_back(const char *s, int i);
int check_next(const char *s, int n, int i);
int check_match(const char *s, int n, int i);
int check_open(const char *s, int b, int i);
int check_start(const char *s, int b, int i);
int check_statement(const char *s, int b, int u);
bool check_same(const char *s, int n, int i, const char *w, int len);
bool check_listed(const char *s, int i, int len, const char *const *list);
bool check_field(const char *s, int b, int i);
bool check_static(const char *s, int b, int at);
const char *check_allocator(const char *s, int e, int i);
void check_bodies(const char *s, int n, CheckScan scan, Findings *f);
void check_add(Findings *f, int at, const char *format, ...);
void check_leaks(const char *s, int b, int e, Findings *f);
void check_vars(const char *s, int b, int e, Findings *f);
void check_frees(const char *s, int b, int e, Findings *f);
void check_nulls(const char *s, int b, int e, Findings *f);
void check_danger(const char *s, int b, int e, Findings *f);
void check_funcs_reset(void);
void check_funcs_scan(const char *path, const char *s, const char *keep, int n, bool header);
void check_funcs_report(void (*add)(const char *path, int line, int col, const char *text));

#endif
