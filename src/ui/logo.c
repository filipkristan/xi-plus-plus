#include "raylib.h"
#include "assets.h"

#define ICON_SIZES 5

__asm__(".section .rodata\n"
        ".global logo_png\nlogo_png:\n.incbin \"assets/logo.png\"\n"
        ".global logo_png_end\nlogo_png_end:\n"
        ".previous\n");
extern const unsigned char logo_png[], logo_png_end[];

void logo_window_icon(void) {
    static const int sizes[ICON_SIZES] = {128, 64, 48, 32, 16};
    Image logo = LoadImageFromMemory(".png", logo_png, (int)(logo_png_end - logo_png));
    if (!logo.data) return;
    Image icons[ICON_SIZES];
    for (int i = 0; i < ICON_SIZES; i++) {
        icons[i] = ImageCopy(logo);
        ImageResize(&icons[i], sizes[i], sizes[i]);
    }
    SetWindowIcons(icons, ICON_SIZES);
    for (int i = 0; i < ICON_SIZES; i++) UnloadImage(icons[i]);
    UnloadImage(logo);
}
