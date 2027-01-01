#ifndef BUILD_PRIVATE_H
#define BUILD_PRIVATE_H

#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "app.h"
#include "lang.h"
#include "build.h"

#define MAX_FILES 128
#define OUTPUT_MAX (256 * 1024)

#define LOG_PATH "/tmp/xi++-build.log"

typedef struct {
    pid_t child;
    int terminal;
    bool building, run_after, project, sanitized;
    int output_from;
    time_t started;
    char exe[600], base[700], dir[600];
} BuildState;

extern BuildState build;

void build_quote(char *out, int size, const char *s);
void build_c_command(const char *path, const char *std, const char *out, char *cmd, int size, bool sanitize);
void output_say(App *a, const char *format, ...);
void output_log(App *a);
void output_log_reset(void);
void output_read(App *a);
void build_close_terminal(void);
pid_t build_spawn_build(const char *cmd);
pid_t build_spawn_program(const char *path);
int build_source_count(void);
int build_seen_count(void);
const char *build_seen(int i);

#endif
