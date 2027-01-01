#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "build.h"
#include "check.h"
#include "util.h"

static bool located(const char *at, Problem *p, const char **rest) {
    for (const char *colon = strchr(at, ':'); colon; colon = strchr(colon + 1, ':')) {
        int line = 0, col = 0, used = 0;
        if (sscanf(colon, ":%d:%d%n", &line, &col, &used) < 2 && sscanf(colon, ":%d%n", &line, &used) < 1) continue;
        if (line <= 0 || colon - at >= (int)sizeof p->path) return false;
        snprintf(p->path, sizeof p->path, "%.*s", (int)(colon - at), at);
        p->line = line;
        p->col = col > 0 ? col : 1;
        if (rest) *rest = colon + used;
        return strncmp(p->path, "/usr/", 5) != 0 && access(p->path, R_OK) == 0;
    }
    return false;
}

static bool frame(const char *line, Problem *p) {
    const char *s = line + strspn(line, " \t");
    const char *in = *s == '#' ? strstr(s, " in ") : NULL;
    const char *path = in ? strchr(in + 4, ' ') : NULL;
    return path && located(path + 1, p, NULL);
}

static void title(const char *line, char *out, int size) {
    const char *at = strstr(line, "AddressSanitizer: ");
    int bytes = 0;
    if (at) {
        at += strlen("AddressSanitizer: ");
        int n = (int)strcspn(at, "(");
        const char *on = strstr(at, " on ");
        if (on && on - at < n) n = (int)(on - at);
        snprintf(out, size, "AddressSanitizer: %.*s", n, at);
    } else if (sscanf(strstr(line, "leak of ") + 8, "%d", &bytes) == 1) {
        snprintf(out, size, "Memory leak: %d byte%s allocated here %s never freed", bytes, plural(bytes), bytes == 1 ? "is" : "are");
    }
}

static int add(App *a, Problem *p, const char *text) {
    snprintf(p->text, sizeof p->text, "%.*s", (int)sizeof p->text - 1, text);
    p->real[0] = '\0';
    p->kind = PROBLEM_ERROR;
    return problems_add(a, p);
}

int sanitize_report(App *a, const char *text) {
    char line[1024], wanted[200] = "";
    int added = 0;
    for (const char *s = text; *s;) {
        int n = (int)strcspn(s, "\n");
        snprintf(line, sizeof line, "%.*s", n, s);
        s += n + (s[n] == '\n');
        Problem p;
        const char *rest;
        char *error = strstr(line, ": runtime error: ");
        if (strstr(line, "ERROR: AddressSanitizer: ") || strstr(line, "Direct leak of ") || strstr(line, "Indirect leak of ")) {
            title(line, wanted, sizeof wanted);
        } else if (error && located(line, &p, &rest) && rest == error) {
            char message[300];
            snprintf(message, sizeof message, "Runtime error: %s", error + strlen(": runtime error: "));
            added += add(a, &p, message);
        } else if (wanted[0] && frame(line, &p)) {
            added += add(a, &p, wanted);
            wanted[0] = '\0';
        }
    }
    return added;
}
