#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include "raylib.h"

#define TAB_WIDTH 4

typedef struct {
    char *s;
    int len, cap;
} Line;

#define COMPLETE_MAX 8
#define COMPLETE_WORD 64

typedef struct {
    char items[COMPLETE_MAX][COMPLETE_WORD];
    int count, selected, prefix_len;
} Completion;

typedef struct Undo Undo;

enum { VISUAL_NONE, VISUAL_CHARS, VISUAL_LINES };

typedef struct {
    int id;
    Line *lines;
    int nlines, caplines;
    int cx, cy, want_cx;
    int top, left;
    int seen_cx, seen_cy, seen_rows;
    bool selecting;
    int ax, ay;
    int visual;
    bool dirty;
    int version;
    char path[512], real[1024];
    Undo *undo;
    Completion complete;
} Editor;

void buffer_init(Editor *e);
void buffer_free(Editor *e);
bool buffer_load(Editor *e, const char *path);
bool buffer_save(Editor *e, const char *path);
void buffer_set_line(Editor *e, int y, const char *s);
void buffer_type(Editor *e, const char *s, int n);
void buffer_newline(Editor *e);
void buffer_backspace(Editor *e);
void buffer_delete(Editor *e);
void buffer_insert_text(Editor *e, const char *s);
void buffer_delete_range(Editor *e, int x0, int y0, int x1, int y1);
char *buffer_copy_range(const Editor *e, int x0, int y0, int x1, int y1);
void buffer_move_lines(Editor *e, int y0, int y1, int dir);
int line_indent(const Line *l);

void edit_word_left(Editor *e);
void edit_word_right(Editor *e);
void edit_delete_word_left(Editor *e);
void edit_delete_word_right(Editor *e);
void edit_indent(Editor *e);
void edit_unindent(Editor *e);
void edit_toggle_comment(Editor *e);
void edit_duplicate(Editor *e);
void edit_move_lines(Editor *e, int dir);

bool selection_active(const Editor *e);
void selection_range(const Editor *e, int *x0, int *y0, int *x1, int *y1);
void selection_anchor(Editor *e, int x, int y);
void selection_clear(Editor *e);
bool selection_delete(Editor *e);
void selection_all(Editor *e);
void selection_copy(Editor *e);
void selection_cut(Editor *e);
void selection_paste(Editor *e);

void pairs_type(Editor *e, char c);
bool pairs_backspace(Editor *e);
void pairs_newline(Editor *e);
bool pairs_match(const Editor *e, int *x0, int *x1, int *y1);

void undo_reset(Editor *e);
void undo_free(Editor *e);
void undo_record(Editor *e, int cx, int cy, bool typing);
void undo_undo(Editor *e);
void undo_redo(Editor *e);
bool undo_can(const Editor *e, bool redo);

#endif
