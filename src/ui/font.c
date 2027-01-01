#include "assets.h"

#define EMBED(name, file) \
    __asm__(".section .rodata\n" \
            ".global " #name "\n" #name ":\n.incbin \"" file "\"\n" \
            ".global " #name "_end\n" #name "_end:\n" \
            ".previous\n"); \
    extern const unsigned char name[], name##_end[]

EMBED(font_regular, "fonts/JetBrainsMono-Regular.ttf");
EMBED(font_bold, "fonts/JetBrainsMono-SemiBold.ttf");

Font font_load(bool bold, int size) {
    const unsigned char *data = bold ? font_bold : font_regular;
    const unsigned char *end = bold ? font_bold_end : font_regular_end;
    Font font = LoadFontFromMemory(".ttf", data, (int)(end - data), size, 0, 0);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    return font;
}
