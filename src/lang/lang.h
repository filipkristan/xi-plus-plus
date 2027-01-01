#ifndef LANG_H
#define LANG_H

#include <stdbool.h>
#include "editor.h"

typedef struct {
    const char *name;
    const char *const *extensions;
    const char *const *keywords;
    const char *const *types;
    const char *const *constants;
    bool line_preproc;
    bool suffix_t_types;
} Language;

const Language *lang_for_path(const char *path);
bool lang_in_list(const char *const *list, const char *s, int n);

enum { H_TEXT, H_KEYWORD, H_TYPE, H_CONSTANT, H_STRING, H_COMMENT, H_PREPROC, H_FUNCTION };

bool syntax_is_word(char c);
void syntax_highlight(const Language *lang, const Line *l, int *comment_depth, unsigned char *out);

void complete_refresh(Editor *e, const Language *lang);
void complete_close(Editor *e);
bool complete_keys(Editor *e);

#endif
