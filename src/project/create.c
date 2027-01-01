#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "project.h"
#include "app.h"
#include "lang.h"

void create_folder(const App *a, char *out, int size) {
    if (a->selected[0]) {
        bool root = strcmp(a->selected, ".") == 0;
        snprintf(out, size, "%s%s", root ? "" : a->selected, root ? "" : "/");
        return;
    }
    snprintf(out, size, "%s", app_doc(a)->path);
    char *slash = strrchr(out, '/');
    if (slash) slash[1] = '\0';
    else out[0] = '\0';
}

static bool valid_name(App *a, const char *name) {
    bool ok = name[0] && !isdigit((unsigned char)name[0]);
    for (const char *s = name; *s; s++)
        if (!syntax_is_word(*s)) ok = false;
    if (!ok) app_say(a, "Use letters, digits and _ only, not starting with a digit");
    return ok;
}

static bool plain_name(App *a, const char *name) {
    bool ok = name[0] && !strchr(name, '/') && strcmp(name, ".") != 0 && strcmp(name, "..") != 0;
    if (!ok) app_say(a, "Type a name without slashes");
    return ok;
}

static bool taken(App *a, const char *path) {
    if (access(path, F_OK) != 0) return false;
    app_say(a, "%s already exists", path);
    return true;
}

static bool write_file(App *a, const char *path, const char *text) {
    FILE *f = fopen(path, "wbx");
    bool ok = f && fputs(text, f) >= 0;
    if (f && fclose(f) != 0) ok = false;
    if (!ok) app_say(a, "Could not create %s", path);
    return ok;
}

static bool open_at_end(App *a, const char *path) {
    if (!docs_open(a, path)) return false;
    Editor *e = app_doc(a);
    e->cy = e->nlines - 1;
    e->cx = e->want_cx = e->lines[e->cy].len;
    return true;
}

bool create_pair(App *a, const char *name) {
    char dir[512], header[1100], source[1100], guard[512], text[2048];
    if (!valid_name(a, name)) return false;
    create_folder(a, dir, sizeof dir);
    snprintf(header, sizeof header, "%s%s.h", dir, name);
    snprintf(source, sizeof source, "%s%s.c", dir, name);
    if (taken(a, header) || taken(a, source)) return false;

    snprintf(guard, sizeof guard, "%s", name);
    for (char *s = guard; *s; s++) *s = (char)toupper((unsigned char)*s);
    snprintf(text, sizeof text, "#ifndef %s_H\n#define %s_H\n\n\n\n#endif\n", guard, guard);
    if (!write_file(a, header, text)) return false;
    snprintf(text, sizeof text, "#include \"%s.h\"\n\n", name);
    if (!write_file(a, source, text)) return false;

    files_expand(a, dir);
    if (!docs_open(a, header)) return true;
    app_doc(a)->cy = 3;
    if (open_at_end(a, source)) app_say(a, "Created %s and %s.h", source, name);
    return true;
}

bool create_file(App *a, const char *name) {
    char dir[512], path[1100];
    if (!plain_name(a, name)) return false;
    create_folder(a, dir, sizeof dir);
    snprintf(path, sizeof path, "%s%s", dir, name);
    if (taken(a, path) || !write_file(a, path, "")) return false;
    files_expand(a, dir);
    if (open_at_end(a, path)) app_say(a, "Created %s", path);
    return true;
}

bool create_dir(App *a, const char *name) {
    char dir[512], path[1100];
    if (!plain_name(a, name)) return false;
    create_folder(a, dir, sizeof dir);
    snprintf(path, sizeof path, "%s%s", dir, name);
    if (taken(a, path)) return false;
    if (mkdir(path, 0755) != 0) {
        app_say(a, "Could not create %s", path);
        return false;
    }
    snprintf(a->selected, sizeof a->selected, "%.*s", (int)sizeof a->selected - 1, path);
    a->selected_doc = app_doc(a)->id;
    files_expand(a, path);
    app_say(a, "Created folder %s, new files go in it", path);
    return true;
}
