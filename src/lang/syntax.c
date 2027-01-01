#include <ctype.h>
#include <string.h>
#include "editor.h"
#include "lang.h"

bool syntax_is_word(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static int word_kind(const Language *lang, const char *w, int n) {
    if (lang_in_list(lang->keywords, w, n)) return H_KEYWORD;
    if (lang_in_list(lang->types, w, n)) return H_TYPE;
    if (lang->suffix_t_types && n > 2 && w[n - 2] == '_' && w[n - 1] == 't') return H_TYPE;
    if (lang_in_list(lang->constants, w, n)) return H_CONSTANT;
    return H_TEXT;
}

static int skip_comment(const char *s, int len, int i, int *depth) {
    while (i < len) {
        if (i + 1 < len && s[i] == '*' && s[i + 1] == '/') {
            *depth = 0;
            return i + 2;
        }
        i++;
    }
    return i;
}

static int skip_string(const char *s, int len, int i, char quote) {
    i++;
    while (i < len && s[i] != quote) i += s[i] == '\\' ? 2 : 1;
    return i < len ? i + 1 : len;
}

void syntax_highlight(const Language *lang, const Line *l, int *comment_depth, unsigned char *out) {
    const char *s = l->s;
    int len = l->len, i = 0;
    int first = line_indent(l);
    bool preproc = lang->line_preproc && *comment_depth == 0 && first < len && s[first] == '#';

    while (i < len) {
        int start = i, kind;
        char c = s[i];
        bool slash = c == '/' && i + 1 < len;
        if (*comment_depth > 0) {
            i = skip_comment(s, len, i, comment_depth);
            kind = H_COMMENT;
        } else if (slash && s[i + 1] == '/') {
            i = len;
            kind = H_COMMENT;
        } else if (slash && s[i + 1] == '*') {
            *comment_depth = 1;
            i = skip_comment(s, len, i + 2, comment_depth);
            kind = H_COMMENT;
        } else if (c == '"' || c == '\'') {
            i = skip_string(s, len, i, c);
            kind = H_STRING;
        } else if (isdigit((unsigned char)c)) {
            while (i < len && (syntax_is_word(s[i]) || s[i] == '.')) i++;
            kind = H_CONSTANT;
        } else if (syntax_is_word(c)) {
            while (i < len && syntax_is_word(s[i])) i++;
            kind = preproc ? H_PREPROC : word_kind(lang, s + start, i - start);
            if (kind == H_TEXT && i < len && s[i] == '(') kind = H_FUNCTION;
        } else {
            i++;
            kind = preproc ? H_PREPROC : H_TEXT;
        }
        memset(out + start, kind, i - start);
    }
}
