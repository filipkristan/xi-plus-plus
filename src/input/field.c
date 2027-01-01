#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "input.h"
#include "util.h"

static int lo(const App *a) {
    return a->input_mark < a->input_cursor ? a->input_mark : a->input_cursor;
}

static int hi(const App *a) {
    return a->input_mark > a->input_cursor ? a->input_mark : a->input_cursor;
}

void field_set(App *a, const char *s) {
    snprintf(a->input, sizeof a->input, "%s", s);
    a->input_len = (int)strlen(a->input);
    a->input_cursor = a->input_mark = a->input_len;
}

void field_select(App *a, int from, int to) {
    a->input_mark = from;
    a->input_cursor = to;
}

static void cut(App *a) {
    int l = lo(a), h = hi(a);
    memmove(a->input + l, a->input + h, a->input_len - h + 1);
    a->input_len -= h - l;
    a->input_cursor = a->input_mark = l;
}

static void insert(App *a, const char *s, int n) {
    cut(a);
    int room = (int)sizeof a->input - 1 - a->input_len, at = a->input_cursor;
    if (n > room) n = room;
    memmove(a->input + at + n, a->input + at, a->input_len - at + 1);
    memcpy(a->input + at, s, n);
    a->input_len += n;
    a->input_cursor = a->input_mark = at + n;
}

static bool word(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static int step(const App *a, int dir, bool ctrl) {
    int i = a->input_cursor;
    if (!ctrl) return i + dir < 0 ? 0 : i + dir > a->input_len ? a->input_len : i + dir;
    if (dir < 0) {
        while (i > 0 && !word(a->input[i - 1])) i--;
        while (i > 0 && word(a->input[i - 1])) i--;
    } else {
        while (i < a->input_len && !word(a->input[i])) i++;
        while (i < a->input_len && word(a->input[i])) i++;
    }
    return i;
}

static void clipboard(App *a, bool ctrl) {
    if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) && lo(a) != hi(a)) {
        char text[512];
        snprintf(text, sizeof text, "%.*s", hi(a) - lo(a), a->input + lo(a));
        SetClipboardText(text);
        if (IsKeyPressed(KEY_X)) cut(a);
    }
    const char *clip = ctrl && key(KEY_V) ? GetClipboardText() : NULL;
    int n = 0;
    while (clip && clip[n] >= 32 && clip[n] < 127) n++;
    if (clip) insert(a, clip, n);
}

bool field_update(App *a) {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    char before[sizeof a->input];
    int ch;
    memcpy(before, a->input, sizeof before);
    while ((ch = GetCharPressed()) > 0) {
        char c = (char)ch;
        if (!ctrl && ch >= 32 && ch < 127) insert(a, &c, 1);
    }
    if (ctrl && IsKeyPressed(KEY_A)) field_select(a, 0, a->input_len);
    clipboard(a, ctrl);
    bool back = key(KEY_BACKSPACE);
    if (back || key(KEY_DELETE)) {
        if (lo(a) == hi(a)) a->input_mark = step(a, back ? -1 : 1, ctrl);
        cut(a);
    }
    int dir = key(KEY_RIGHT) - key(KEY_LEFT);
    if (dir || key(KEY_HOME) || key(KEY_END)) {
        int to = dir ? step(a, dir, ctrl) : key(KEY_HOME) ? 0 : a->input_len;
        if (dir && !shift && lo(a) != hi(a)) to = dir < 0 ? lo(a) : hi(a);
        a->input_cursor = to;
        if (!shift) a->input_mark = to;
    }
    return strcmp(before, a->input) != 0;
}
