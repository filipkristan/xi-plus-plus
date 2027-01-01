#include "assets.h"
#include "menu.h"

#define THICK 1.6f

static void strip(float x, float y, const float (*p)[2], int n, Color color) {
    for (int i = 0; i < n; i++) {
        Vector2 b = {x + p[i][0], y + p[i][1]};
        if (i) DrawLineEx((Vector2){x + p[i - 1][0], y + p[i - 1][1]}, b, THICK, color);
        DrawCircleV(b, THICK / 2, color);
    }
}

#define STRIP(...) do { \
        static const float P[][2] = {__VA_ARGS__}; \
        strip(x, y, P, sizeof P / sizeof *P, color); \
    } while (0)

void icon_draw(int cmd, float x, float y, Color color) {
    switch (cmd) {
    case CMD_NEW:
    case CMD_NEW_MENU:
        STRIP({1, -8}, {-6, -8}, {-6, 8}, {6, 8}, {6, -3}, {1, -8}, {1, -3}, {6, -3});
        break;
    case CMD_OPEN:
        STRIP({-8, 7}, {-8, -7}, {-2, -7}, {0, -4}, {8, -4}, {8, 7}, {-8, 7});
        break;
    case CMD_SAVE:
        STRIP({-7, -7}, {4, -7}, {7, -4}, {7, 7}, {-7, 7}, {-7, -7});
        STRIP({-3, -7}, {-3, -3}, {3, -3}, {3, -7});
        STRIP({-4, 7}, {-4, 1}, {4, 1}, {4, 7});
        break;
    case CMD_UNDO:
        STRIP({-3, -7}, {-7, -3}, {-3, 1});
        STRIP({-7, -3}, {3, -3}, {6, -1.7f}, {7.5f, 1.5f}, {6, 4.7f}, {3, 6}, {-1, 6});
        break;
    case CMD_REDO:
        STRIP({3, -7}, {7, -3}, {3, 1});
        STRIP({7, -3}, {-3, -3}, {-6, -1.7f}, {-7.5f, 1.5f}, {-6, 4.7f}, {-3, 6}, {1, 6});
        break;
    case CMD_RUN:
        DrawTriangle((Vector2){x - 4, y - 6}, (Vector2){x - 4, y + 6}, (Vector2){x + 6, y}, color);
        break;
    case CMD_STOP:
        DrawRectangleRounded((Rectangle){x - 5, y - 5, 10, 10}, 0.3f, 4, color);
        break;
    case CMD_FIND:
        STRIP({4.5f, -1}, {3, 2.7f}, {-0.5f, 4.2f}, {-4, 2.7f}, {-5.5f, -1}, {-4, -4.7f}, {-0.5f, -6.2f}, {3, -4.7f}, {4.5f, -1});
        STRIP({3, 2.7f}, {7, 7});
        break;
    case CMD_CREATE:
        STRIP({-5, 0}, {5, 0});
        STRIP({0, -5}, {0, 5});
        break;
    case CMD_COLLAPSE:
        STRIP({-6, -6}, {6, -6}, {6, 6}, {-6, 6}, {-6, -6});
        STRIP({-3, 0}, {3, 0});
        break;
    }
}

void icon_cross(float x, float y, float r, Color color) {
    DrawLineEx((Vector2){x - r, y - r}, (Vector2){x + r, y + r}, THICK, color);
    DrawLineEx((Vector2){x + r, y - r}, (Vector2){x - r, y + r}, THICK, color);
}

void icon_arrow(float x, float y, bool open, Color color) {
    if (open) STRIP({-4, -2}, {0, 2}, {4, -2});
    else STRIP({-2, -4}, {2, 0}, {-2, 4});
}
