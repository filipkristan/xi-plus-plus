#ifndef RAYLIB_H
#define RAYLIB_H

#include <stdbool.h>

typedef struct Vector2 { float x, y; } Vector2;
typedef struct Rectangle { float x, y, width, height; } Rectangle;
typedef struct Color { unsigned char r, g, b, a; } Color;
typedef struct Texture2D { unsigned int id; int width, height, mipmaps, format; } Texture2D;
typedef struct Image { void *data; int width, height, mipmaps, format; } Image;
typedef struct GlyphInfo GlyphInfo;
typedef struct Font {
    int baseSize, glyphCount, glyphPadding;
    Texture2D texture;
    Rectangle *recs;
    GlyphInfo *glyphs;
} Font;

typedef struct rlRenderBatch {
    int bufferCount, currentBuffer;
    void *vertexBuffer, *draws;
    int drawCounter;
    float currentDepth;
} rlRenderBatch;

#define RAYWHITE ((Color){245, 245, 245, 255})
#define MAROON   ((Color){190, 33, 55, 255})
#define DARKGRAY ((Color){80, 80, 80, 255})

#define FLAG_WINDOW_RESIZABLE 0x00000004
#define FLAG_VSYNC_HINT       0x00000040
#define FLAG_MSAA_4X_HINT     0x00000020
#define TEXTURE_FILTER_BILINEAR 1
#define MOUSE_BUTTON_LEFT 0
#define MOUSE_BUTTON_RIGHT 1
#define MOUSE_BUTTON_MIDDLE 2
#define MOUSE_CURSOR_DEFAULT 0
#define MOUSE_CURSOR_IBEAM 2
#define MOUSE_CURSOR_RESIZE_NS 6
#define LOG_WARNING 4

enum {
    KEY_SPACE = 32, KEY_MINUS = 45, KEY_SLASH = 47, KEY_ZERO = 48, KEY_EQUAL = 61, KEY_GRAVE = 96, KEY_A = 65, KEY_C = 67, KEY_D = 68, KEY_F = 70, KEY_G = 71, KEY_N = 78, KEY_O = 79, KEY_R = 82,
    KEY_S = 83, KEY_U = 85, KEY_V = 86, KEY_W = 87, KEY_X = 88, KEY_Y = 89, KEY_Z = 90,
    KEY_ESCAPE = 256, KEY_ENTER = 257, KEY_TAB = 258, KEY_BACKSPACE = 259,
    KEY_INSERT = 260, KEY_DELETE = 261, KEY_RIGHT = 262, KEY_LEFT = 263, KEY_DOWN = 264, KEY_UP = 265,
    KEY_PAGE_UP = 266, KEY_PAGE_DOWN = 267, KEY_HOME = 268, KEY_END = 269,
    KEY_F1 = 290, KEY_F2 = 291, KEY_F3 = 292, KEY_F5 = 294, KEY_F6 = 295, KEY_F7 = 296, KEY_F8 = 297, KEY_F10 = 299,
    KEY_KP_0 = 320, KEY_KP_DIVIDE = 331, KEY_KP_SUBTRACT = 333, KEY_KP_ADD = 334, KEY_KP_ENTER = 335,
    KEY_LEFT_SHIFT = 340, KEY_LEFT_CONTROL = 341, KEY_LEFT_ALT = 342,
    KEY_RIGHT_SHIFT = 344, KEY_RIGHT_CONTROL = 345, KEY_MENU = 348,
};

void SetConfigFlags(unsigned int flags);
void SetTraceLogLevel(int logLevel);
void InitWindow(int width, int height, const char *title);
void CloseWindow(void);
bool WindowShouldClose(void);
void SetExitKey(int key);
void SetTargetFPS(int fps);
void SetWindowTitle(const char *title);
void SetWindowMinSize(int width, int height);
void SetWindowIcons(Image *images, int count);
void SetWindowIcon(Image image);
Image LoadImageFromMemory(const char *fileType, const unsigned char *fileData, int dataSize);
Image ImageCopy(Image image);
void ImageResize(Image *image, int newWidth, int newHeight);
void UnloadImage(Image image);
void SetMouseCursor(int cursor);
int GetScreenWidth(void);
int GetScreenHeight(void);

rlRenderBatch rlLoadRenderBatch(int numBuffers, int bufferElements);
void rlUnloadRenderBatch(rlRenderBatch batch);
void rlSetRenderBatchActive(rlRenderBatch *batch);

void BeginDrawing(void);
void EndDrawing(void);
void ClearBackground(Color color);
void BeginScissorMode(int x, int y, int width, int height);
void EndScissorMode(void);

bool IsKeyPressed(int key);
bool IsKeyPressedRepeat(int key);
bool IsKeyReleased(int key);
bool IsKeyDown(int key);
bool IsWindowFocused(void);
int GetKeyPressed(void);
int GetCharPressed(void);
bool IsMouseButtonPressed(int button);
bool IsMouseButtonDown(int button);
Vector2 GetMousePosition(void);
float GetMouseWheelMove(void);

void DrawRectangle(int x, int y, int width, int height, Color color);
void DrawRectangleRec(Rectangle rec, Color color);
void DrawRectangleRounded(Rectangle rec, float roundness, int segments, Color color);
void DrawLineEx(Vector2 startPos, Vector2 endPos, float thick, Color color);
void DrawTriangle(Vector2 v1, Vector2 v2, Vector2 v3, Color color);
bool CheckCollisionPointRec(Vector2 point, Rectangle rec);
void DrawCircleV(Vector2 center, float radius, Color color);
void DrawText(const char *text, int posX, int posY, int fontSize, Color color);
float GetFrameTime(void);
Font GetFontDefault(void);
Font LoadFontEx(const char *fileName, int fontSize, int *codepoints, int codepointCount);
Font LoadFontFromMemory(const char *fileType, const unsigned char *fileData, int dataSize, int fontSize, int *codepoints, int codepointCount);
bool IsFontValid(Font font);
void UnloadFont(Font font);
void SetTextureFilter(Texture2D texture, int filter);
void DrawTextEx(Font font, const char *text, Vector2 position, float fontSize, float spacing, Color tint);
void DrawTextCodepoint(Font font, int codepoint, Vector2 position, float fontSize, Color tint);
Vector2 MeasureTextEx(Font font, const char *text, float fontSize, float spacing);
bool FileExists(const char *fileName);
double GetTime(void);
void SetClipboardText(const char *text);
const char *GetClipboardText(void);

#endif
