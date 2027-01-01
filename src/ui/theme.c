#include "lang.h"
#include "theme.h"

#define RGB(hex) {(hex) >> 16 & 255, (hex) >> 8 & 255, (hex) & 255, 255}

static const Theme DARK = {
    .face = RGB(0x202228), .edit = RGB(0x18191d), .edge = RGB(0x2d3038),
    .ink = RGB(0xd7dae0), .dim = RGB(0x8b909c), .faint = RGB(0x5a5f6b),
    .hover = RGB(0x2b2e36), .select = RGB(0x2a3654), .line = RGB(0x1f2126), .popup = RGB(0x262930),
    .accent = RGB(0x6c9bff), .on_accent = RGB(0x10131a),
    .red = RGB(0xf47174), .yellow = RGB(0xeebf5c), .green = RGB(0x5fcf87),
    .syntax = {
        [H_TEXT]     = RGB(0xd7dae0),
        [H_KEYWORD]  = RGB(0xb794f6),
        [H_TYPE]     = RGB(0x6cb6ff),
        [H_CONSTANT] = RGB(0xf2a97e),
        [H_STRING]   = RGB(0x8fd19e),
        [H_COMMENT]  = RGB(0x757b87),
        [H_PREPROC]  = RGB(0xf48fb1),
        [H_FUNCTION] = RGB(0xe3cf8f),
    },
};

static const Theme LIGHT = {
    .face = RGB(0xf5f6f8), .edit = RGB(0xffffff), .edge = RGB(0xe2e4e9),
    .ink = RGB(0x24272e), .dim = RGB(0x666c79), .faint = RGB(0x9aa0ab),
    .hover = RGB(0xe9ebef), .select = RGB(0xd6e2ff), .line = RGB(0xf6f7fa), .popup = RGB(0xffffff),
    .accent = RGB(0x3b6ef5), .on_accent = RGB(0xffffff),
    .red = RGB(0xd9363e), .yellow = RGB(0xb97900), .green = RGB(0x1c9a50),
    .syntax = {
        [H_TEXT]     = RGB(0x24272e),
        [H_KEYWORD]  = RGB(0x7c3aed),
        [H_TYPE]     = RGB(0x0b6bcb),
        [H_CONSTANT] = RGB(0xc2410c),
        [H_STRING]   = RGB(0x15803d),
        [H_COMMENT]  = RGB(0x727986),
        [H_PREPROC]  = RGB(0xbe185d),
        [H_FUNCTION] = RGB(0x8a6100),
    },
};

typedef struct {
    Color accent, select;
} Accent;

static const Accent C_ACCENT[] = {{RGB(0xb0c4de), RGB(0x2c334f)}, {RGB(0x3c4cc4), RGB(0xdee1f5)}};

const Theme *theme_get(const App *a) {
    static Theme theme;
    const Language *lang = lang_for_path(app_doc(a)->path);
    theme = a->dark ? DARK : LIGHT;
    if (lang) {
        const Accent *accent = &C_ACCENT[a->dark ? 0 : 1];
        theme.accent = accent->accent;
        theme.select = accent->select;
    }
    return &theme;
}
