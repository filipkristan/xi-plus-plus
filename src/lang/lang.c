#include <string.h>
#include "lang.h"

static const char *C_EXTENSIONS[] = {".c", ".h", NULL};
static const char *C_KEYWORDS[] = {
    "if", "else", "for", "while", "do", "switch", "case", "default", "break",
    "continue", "return", "goto", "sizeof", "typedef", "struct", "union", "enum",
    "static", "const", "extern", "inline", "volatile", "register", "restrict", NULL,
};
static const char *C_TYPES[] = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "bool", "_Bool", NULL,
};
static const char *C_CONSTANTS[] = {"true", "false", "NULL", NULL};

static const Language LANGUAGES[] = {
    {
        .name = "C",
        .extensions = C_EXTENSIONS,
        .keywords = C_KEYWORDS,
        .types = C_TYPES,
        .constants = C_CONSTANTS,
        .line_preproc = true,
        .suffix_t_types = true,
    },
};

bool lang_in_list(const char *const *list, const char *s, int n) {
    for (; *list; list++)
        if ((int)strlen(*list) == n && memcmp(*list, s, n) == 0) return true;
    return false;
}

const Language *lang_for_path(const char *path) {
    if (!path[0]) return &LANGUAGES[0];
    const char *ext = strrchr(path, '.');
    if (!ext) return NULL;
    for (size_t i = 0; i < sizeof LANGUAGES / sizeof *LANGUAGES; i++)
        for (const char *const *e = LANGUAGES[i].extensions; *e; e++)
            if (strcmp(ext, *e) == 0) return &LANGUAGES[i];
    return NULL;
}
