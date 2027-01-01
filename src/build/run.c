#define _GNU_SOURCE
#include "build_private.h"
#include "check.h"
#include "build.h"
#include "util.h"

static bool has_main(const Editor *e) {
    const char *want = "main(";
    int n = (int)strlen(want);
    for (int y = 0; y < e->nlines; y++) {
        const Line *l = &e->lines[y];
        for (int x = 0; x + n <= l->len; x++)
            if ((x == 0 || !syntax_is_word(l->s[x - 1])) && memcmp(l->s + x, want, n) == 0) return true;
    }
    return false;
}

static const Editor *program(const App *a) {
    const Editor *e = app_doc(a);
    const Language *lang = lang_for_path(e->path);
    if (!lang || has_main(e)) return e;
    for (int i = 0; i < a->ndocs; i++) {
        const Editor *other = a->docs[i];
        if (other->path[0] && lang_for_path(other->path) == lang && has_main(other)) return other;
    }
    return e;
}

static void started(App *a, pid_t pid) {
    build.child = pid;
    a->running = pid > 0;
    if (pid <= 0) app_say(a, "Could not start a process");
}

static void begin(App *a, bool run) {
    run_stop();
    problems_clear(a);
    output_log_reset();
    a->build = BUILD_NONE;
    a->output_len = a->panel_top = 0;
    build.started = time(NULL);
    build.run_after = run;
    build.building = true;
    build.sanitized = false;
}

static void check_code(App *a) {
    check_reset(a->checks);
    if (!a->checks) return;
    if (build.project) check_dir(build.dir);
    for (int i = 0; !build.project && i < build_seen_count(); i++) check_file(build_seen(i));
    check_finish();
    check_report(a);
    for (int i = 0; i < a->nproblems; i++)
        output_say(a, "%s:%d:%d: warning: %s\n", a->problems[i].path, a->problems[i].line, a->problems[i].col, a->problems[i].text);
    output_say(a, "Code check: %d possible problem%s in %d file%s\n\n", check_count(), plural(check_count()),
               check_files(), plural(check_files()));
}

static bool start_project(App *a, bool run) {
    char cmd[4096];
    int kind = a->single_file ? BUILDER_NONE : builder_detect(a, build.dir, sizeof build.dir);
    if (!kind) return false;
    if (!docs_save_all(a)) return true;
    begin(a, run);
    build.project = true;
    builder_command(kind, build.dir, cmd, sizeof cmd, build.base, sizeof build.base);
    a->show_panel = true;
    a->panel = PANEL_OUTPUT;
    check_code(a);
    output_say(a, "> %s\n", cmd);
    app_say(a, "Building with %s%s%s...", builder_name(kind), strcmp(build.dir, ".") ? " in " : "",
            strcmp(build.dir, ".") ? build.dir : "");
    started(a, build_spawn_build(cmd));
    return true;
}

static void start(App *a, bool run) {
    if (start_project(a, run)) return;
    const Editor *e = program(a);
    const Language *lang = lang_for_path(e->path);
    if (!e->path[0]) {
        app_say(a, "Save the file first (Ctrl+S)");
        return;
    }
    if (!lang) {
        app_say(a, "No Makefile or other build file found, and single-file builds only handle C");
        return;
    }
    if (!docs_save_all(a)) return;
    begin(a, run);
    build.project = false;
    snprintf(build.base, sizeof build.base, ".");

    snprintf(build.exe, sizeof build.exe, "/tmp/xi++-%s", path_base(e->path));
    char *dot = strrchr(build.exe, '.');
    if (dot) *dot = '\0';

    char out[1300], cmd[4096], extra[64] = "";
    build_quote(out, sizeof out, build.exe);
    build.sanitized = a->checks & CHECK_SANITIZE;
    build_c_command(e->path, C_STANDARDS[a->c_std].flag, out, cmd, sizeof cmd, build.sanitized);
    if (build_source_count() > 1) snprintf(extra, sizeof extra, " (+%d files)", build_source_count() - 1);
    check_code(a);
    output_say(a, "> %s\n", cmd);
    app_say(a, "Building %s%s...", e->path, extra);
    started(a, build_spawn_build(cmd));
}

void run_start(App *a) {
    start(a, true);
}

void run_build(App *a) {
    start(a, false);
}

static void build_failed(App *a) {
    int errors, warnings;
    problems_count(a, &errors, &warnings);
    a->build = BUILD_FAILED;
    a->show_panel = true;
    a->panel = errors ? PANEL_ERRORS : PANEL_OUTPUT;
    a->panel_top = 0;
    if (errors) app_say(a, "Build failed: %d error%s, %d warning%s", errors, plural(errors), warnings, plural(warnings));
    else app_say(a, "Build failed, see Output");
}

static bool sanitizer_found(App *a) {
    int from = build.output_from <= a->output_len ? build.output_from : 0;
    int found = build.sanitized && a->output ? sanitize_report(a, a->output + from) : 0;
    if (!found) return false;
    a->show_panel = true;
    a->panel = PANEL_ERRORS;
    a->panel_top = 0;
    app_say(a, "Sanitizer found %d problem%s while the program ran, see Errors", found, plural(found));
    return true;
}

static void program_ended(App *a, int status) {
    output_read(a);
    build_close_terminal();
    if (sanitizer_found(a)) return;
    if (WIFSIGNALED(status)) {
        app_say(a, "Program crashed: %s", strsignal(WTERMSIG(status)));
        output_say(a, "\nProgram crashed: %s\n", strsignal(WTERMSIG(status)));
        return;
    }
    app_say(a, "Program exited with code %d", WEXITSTATUS(status));
    output_say(a, "\nProgram exited with code %d\n", WEXITSTATUS(status));
}

void run_poll(App *a) {
    int status;
    output_read(a);
    if (build.building && build.child > 0) output_log(a);
    if (build.child <= 0 || waitpid(build.child, &status, WNOHANG) != build.child) return;
    build.child = -1;
    a->running = false;
    if (!build.building) {
        program_ended(a, status);
        return;
    }
    build.building = false;
    output_log(a);
    problems_load(a, LOG_PATH, build.base);
    check_report(a);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        build_failed(a);
        return;
    }
    a->build = BUILD_OK;
    if (!build.run_after || (build.project && !builder_program(build.dir, build.started - 1, build.exe, sizeof build.exe))) {
        const char *note = build.run_after ? ", but no program was found to run" : "";
        output_say(a, "\nBuild finished%s\n", note);
        if (check_count() && !build.run_after) app_say(a, "Build finished, code check found %d possible problem%s (F8)", check_count(), plural(check_count()));
        else app_say(a, "Build finished%s", note);
        return;
    }
    a->show_panel = true;
    a->panel = PANEL_OUTPUT;
    a->panel_top = 0;
    output_say(a, "> %s\n", build.exe);
    app_say(a, "Running %s", build.exe);
    build.output_from = a->output_len;
    started(a, build_spawn_program(build.exe));
}
