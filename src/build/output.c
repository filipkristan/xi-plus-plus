#define _GNU_SOURCE
#include "build_private.h"

static void output_add(App *a, const char *s, int n) {
    static int escape;
    if (!a->output) a->output = malloc(OUTPUT_MAX + 1);
    for (int i = 0; i < n; i++) {
        char c = s[i];
        if (c == '\033') {
            escape = 1;
        } else if (escape == 1) {
            escape = c == '[' ? 2 : 0;
        } else if (escape == 2) {
            if (c >= '@' && c <= '~') escape = 0;
        } else if (c == '\n' || c == '\t' || (unsigned char)c >= ' ') {
            if (a->output_len > OUTPUT_MAX - TAB_WIDTH) {
                a->output_len = OUTPUT_MAX / 2;
                memmove(a->output, a->output + OUTPUT_MAX / 2 - TAB_WIDTH, a->output_len);
            }
            int count = c == '\t' ? TAB_WIDTH : 1;
            while (count--) a->output[a->output_len++] = c == '\t' ? ' ' : c;
        }
    }
    a->output[a->output_len] = '\0';
}

void output_say(App *a, const char *format, ...) {
    char text[4200];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(text, sizeof text, format, args);
    va_end(args);
    output_add(a, text, n < (int)sizeof text ? n : (int)sizeof text - 1);
}

static long log_seen;

void output_log_reset(void) {
    log_seen = 0;
}

void output_log(App *a) {
    char part[4096];
    size_t n;
    FILE *f = fopen(LOG_PATH, "r");
    if (f && fseek(f, log_seen, SEEK_SET) != 0) log_seen = 0;
    while (f && (n = fread(part, 1, sizeof part, f)) > 0) {
        output_add(a, part, (int)n);
        log_seen += (long)n;
    }
    if (f) fclose(f);
}

void output_read(App *a) {
    char part[4096];
    ssize_t n;
    for (int i = 0; build.terminal >= 0 && i < 16 && (n = read(build.terminal, part, sizeof part)) > 0; i++)
        output_add(a, part, (int)n);
}
