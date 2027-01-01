#define _GNU_SOURCE
#include "build_private.h"

BuildState build = {.child = -1, .terminal = -1};

void build_close_terminal(void) {
    if (build.terminal >= 0) close(build.terminal);
    build.terminal = -1;
}

pid_t build_spawn_build(const char *cmd) {
    FILE *log = fopen(LOG_PATH, "w");
    if (log) fclose(log);
    pid_t pid = fork();
    if (pid > 0) setpgid(pid, pid);
    if (pid != 0) return pid;
    setpgid(0, 0);
    int fd = open(LOG_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    dup2(fd, 1);
    dup2(fd, 2);
    close(fd);
    setenv("LC_ALL", "C", 1);
    execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
    _exit(127);
}

pid_t build_spawn_program(const char *path) {
    int slave = -1;
    build.terminal = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (build.terminal >= 0 && grantpt(build.terminal) == 0 && unlockpt(build.terminal) == 0)
        slave = open(ptsname(build.terminal), O_RDWR | O_NOCTTY);
    if (build.terminal >= 0) fcntl(build.terminal, F_SETFL, O_NONBLOCK);
    pid_t pid = fork();
    if (pid == 0) {
        setpgid(0, 0);
        if (slave >= 0) {
            dup2(slave, 1);
            dup2(slave, 2);
            close(slave);
        }
        execl(path, path, (char *)NULL);
        _exit(127);
    }
    if (slave >= 0) close(slave);
    if (pid > 0) setpgid(pid, pid);
    return pid;
}

void run_stop(void) {
    if (build.child > 0) {
        if (kill(-build.child, SIGTERM) != 0) kill(build.child, SIGTERM);
        for (int i = 0; i < 50 && waitpid(build.child, NULL, WNOHANG) == 0; i++) {
            if (i == 49) {
                if (kill(-build.child, SIGKILL) != 0) kill(build.child, SIGKILL);
                waitpid(build.child, NULL, 0);
            }
            usleep(10000);
        }
    }
    build.child = -1;
    build_close_terminal();
}

void run_cancel(App *a) {
    if (!a->running) return;
    output_read(a);
    run_stop();
    a->running = false;
    a->build = BUILD_NONE;
    output_say(a, "\nStopped\n");
    app_say(a, "Stopped");
}
