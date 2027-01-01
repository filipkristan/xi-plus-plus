#ifndef APP_H
#define APP_H

#include "editor.h"

#define DOCS_MAX 32
#define PROBLEMS_MAX 64
#define CONFIRM_SECONDS 4.0
#define FONT_SIZE 20
#define FONT_SIZE_MIN 10
#define FONT_SIZE_MAX 48
#define FONT_SIZE_STEP 2

enum { PROMPT_NONE, PROMPT_SAVE, PROMPT_OPEN, PROMPT_FIND, PROMPT_GOTO, PROMPT_PAIR, PROMPT_FILE, PROMPT_FOLDER, PROMPT_COMMAND, PROMPT_RENAME, PROMPT_DELETE };
enum { PROBLEM_NONE, PROBLEM_WARNING, PROBLEM_ERROR };
enum { FOCUS_TEXT, FOCUS_TOOLS, FOCUS_FILES, FOCUS_TABS, FOCUS_PANEL, FOCUS_COUNT };
enum { PANEL_ERRORS, PANEL_OUTPUT, PANEL_TERMINAL, PANEL_COUNT };
enum { ABOUT_NONE, ABOUT_APP, ABOUT_KEYS };
enum { BUILD_NONE, BUILD_OK, BUILD_FAILED };

typedef struct {
    char path[512], real[1024], text[256];
    int line, col, kind;
} Problem;

typedef struct {
    char path[512];
    const char *name;
    int depth;
    bool dir, open;
} Entry;

typedef struct {
    Editor *docs[DOCS_MAX];
    int ndocs, active;
    char message[1024];
    double quit_until;

    int prompt;
    char input[512];
    int input_len, input_cursor, input_mark;
    int quick_item;
    char find[512];

    Problem problems[PROBLEMS_MAX];
    int nproblems, problem, problem_seen;
    int build;
    bool running;
    char *output;
    int output_len;

    bool show_panel, show_files, typing;
    int panel, panel_top, panel_height;

    char root[1024], selected[512], renaming[512];
    char dragging[512], drop[512], cut[512];
    int selected_doc;
    Entry *entries;
    int nentries, files_top;

    int menu, menu_item;
    Vector2 popup_at;
    char target[512], deleting[512];
    int target_tab;
    int focus, focus_item;
    int about, about_top;
    int font_size;
    bool dark;
    int c_std;
    bool single_file;
    int checks;
    bool quit;

    bool vi;
    int vi_mode;
    char vi_pending[16];
} App;

Editor *app_doc(const App *a);
void app_say(App *a, const char *format, ...);

void docs_new(App *a);
bool docs_open(App *a, const char *path);
bool docs_save(App *a, Editor *e, const char *path);
bool docs_save_all(App *a);
void docs_close(App *a, int i);
void docs_step(App *a, int dir);
bool docs_dirty(const App *a);
void docs_free(App *a);
void path_real(const char *path, char *out, int size);

typedef struct {
    const char *flag, *label;
} CStandard;

#define C_STANDARD_COUNT 5
#define C_STANDARD_DEFAULT 1
extern const CStandard C_STANDARDS[C_STANDARD_COUNT];

void settings_load(App *a);
void settings_save(App *a);

#endif
