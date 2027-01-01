#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "check_flags.h"
#include "app.h"

const CStandard C_STANDARDS[C_STANDARD_COUNT] = {
    {"c89", "C89"}, {"c99", "C99"}, {"c11", "C11"}, {"c17", "C17"}, {"c23", "C23"},
};

static bool settings_path(char *out, int size, bool create) {
    const char *config = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
    char dir[512];
    if (config && config[0]) snprintf(dir, sizeof dir, "%s", config);
    else if (home) snprintf(dir, sizeof dir, "%s/.config", home);
    else return false;
    if (create) mkdir(dir, 0755);
    snprintf(out, size, "%s/xi++", dir);
    if (create) mkdir(out, 0755);
    snprintf(out, size, "%s/xi++/settings", dir);
    return true;
}

void settings_load(App *a) {
    char path[600], name[16], value[16];
    a->dark = true;
    a->c_std = C_STANDARD_DEFAULT;
    a->font_size = FONT_SIZE;
    a->checks = CHECK_ALL;
    FILE *f = settings_path(path, sizeof path, false) ? fopen(path, "r") : NULL;
    if (!f) return;
    while (fscanf(f, "%15s %15s", name, value) == 2) {
        if (strcmp(name, "theme") == 0) a->dark = strcmp(value, "light") != 0;
        if (strcmp(name, "vi") == 0 || strcmp(name, "vim") == 0) a->vi = strcmp(value, "on") == 0;
        for (int i = 0; i < CHECK_KINDS; i++) {
            if (strcmp(name, CHECK_SETTINGS[i].name) != 0) continue;
            if (strcmp(value, "off") == 0) a->checks &= ~CHECK_SETTINGS[i].flag;
            else a->checks |= CHECK_SETTINGS[i].flag;
        }
        if (strcmp(name, "build") == 0) a->single_file = strcmp(value, "file") == 0;
        int size = strcmp(name, "font") == 0 ? atoi(value) : 0;
        if (size >= FONT_SIZE_MIN && size <= FONT_SIZE_MAX) a->font_size = size;
        for (int i = 0; strcmp(name, "cstd") == 0 && i < C_STANDARD_COUNT; i++)
            if (strcmp(value, C_STANDARDS[i].flag) == 0) a->c_std = i;
    }
    fclose(f);
}

void settings_save(App *a) {
    char path[600];
    FILE *f = settings_path(path, sizeof path, true) ? fopen(path, "w") : NULL;
    if (!f) {
        app_say(a, "Could not save the settings");
        return;
    }
    fprintf(f, "theme %s\nvi %s\ncstd %s\nbuild %s\nfont %d\n", a->dark ? "dark" : "light", a->vi ? "on" : "off",
            C_STANDARDS[a->c_std].flag, a->single_file ? "file" : "project", a->font_size);
    for (int i = 0; i < CHECK_KINDS; i++)
        fprintf(f, "%s %s\n", CHECK_SETTINGS[i].name, a->checks & CHECK_SETTINGS[i].flag ? "on" : "off");
    fclose(f);
}
