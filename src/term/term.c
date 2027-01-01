#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include "term.h"
#include "util.h"

#define ENDED "\r\n[The shell has exited, press Enter to start a new one]\r\n"

static int master = -1, cols, rows;
static pid_t child = -1;
static bool ended;

static const struct {
    int key;
    const char *seq;
} KEYS[] = {
    {KEY_ENTER, "\r"}, {KEY_KP_ENTER, "\r"}, {KEY_DELETE, "\033[3~"},
    {KEY_UP, "\033[A"}, {KEY_DOWN, "\033[B"}, {KEY_RIGHT, "\033[C"}, {KEY_LEFT, "\033[D"},
    {KEY_HOME, "\033[H"}, {KEY_END, "\033[F"}, {KEY_PAGE_UP, "\033[5~"}, {KEY_PAGE_DOWN, "\033[6~"},
};

bool term_running(void) {
    return child > 0;
}

static void send(const char *s, int n) {
    if (master >= 0 && n > 0 && write(master, s, (size_t)n) < 0) return;
}

static void resize(int c, int r) {
    c = c < 2 ? 2 : c > TERM_COLS ? TERM_COLS : c;
    r = r < 2 ? 2 : r;
    if (c == cols && r == rows) return;
    struct winsize ws = {.ws_row = (unsigned short)r, .ws_col = (unsigned short)c};
    cols = c;
    rows = r;
    screen_width(c);
    if (master >= 0) ioctl(master, TIOCSWINSZ, &ws);
}

static void child_start(const char *name) {
    const char *shell = getenv("SHELL");
    if (!shell || !shell[0]) shell = "/bin/sh";
    setsid();
    int slave = open(name, O_RDWR);
    if (slave < 0) _exit(127);
    ioctl(slave, TIOCSCTTY, 0);
    dup2(slave, 0);
    dup2(slave, 1);
    dup2(slave, 2);
    if (slave > 2) close(slave);
    setenv("TERM", "dumb", 1);
    setenv("PAGER", "cat", 1);
    setenv("GIT_PAGER", "cat", 1);
    unsetenv("COLUMNS");
    unsetenv("LINES");
    signal(SIGPIPE, SIG_DFL);
    execl(shell, shell, (char *)NULL);
    _exit(127);
}

static void finish(bool reaped) {
    if (reaped) child = -1;
    term_close();
    ended = true;
    screen_feed(ENDED, (int)strlen(ENDED));
}

static void start(void) {
    ended = false;
    master = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
        term_close();
        ended = true;
        screen_feed("Could not open a terminal\r\n", 27);
        return;
    }
    struct winsize ws = {.ws_row = (unsigned short)rows, .ws_col = (unsigned short)cols};
    ioctl(master, TIOCSWINSZ, &ws);
    char name[256];
    if (ptsname_r(master, name, sizeof name) != 0) name[0] = '\0';
    child = fork();
    if (child == 0) child_start(name);
    if (child < 0) {
        finish(false);
        return;
    }
    fcntl(master, F_SETFL, O_NONBLOCK);
}

void term_update(const App *a, int c, int r) {
    char part[8192];
    ssize_t n = -1;
    resize(c, r);
    if (child <= 0 && !ended && a->show_panel && a->panel == PANEL_TERMINAL) start();
    if (child <= 0) return;
    bool reaped = waitpid(child, NULL, WNOHANG) == child;
    for (int i = 0; i < 16 && (n = read(master, part, sizeof part)) > 0; i++) screen_feed(part, (int)n);
    bool gone = n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR);
    if (gone || reaped) finish(reaped);
}

static void type_char(int ch) {
    char s[4];
    int n = 0;
    if (ch < 0x80) {
        s[n++] = (char)ch;
    } else if (ch < 0x800) {
        s[n++] = (char)(0xc0 | ch >> 6);
        s[n++] = (char)(0x80 | (ch & 0x3f));
    } else {
        s[n++] = (char)(0xe0 | ch >> 12);
        s[n++] = (char)(0x80 | (ch >> 6 & 0x3f));
        s[n++] = (char)(0x80 | (ch & 0x3f));
    }
    send(s, n);
}

static void paste(void) {
    const char *text = GetClipboardText();
    if (text) send(text, (int)strlen(text));
}

void term_keys(App *a) {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int ch;
    if (IsKeyPressed(KEY_ESCAPE)) {
        a->typing = false;
        return;
    }
    if (child <= 0) {
        while (GetCharPressed() > 0) {}
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) start();
        return;
    }
    while ((ch = GetCharPressed()) > 0) {
        if (ctrl || ch >= 0x10000) continue;
        a->panel_top = 0;
        type_char(ch);
    }
    for (size_t i = 0; i < sizeof KEYS / sizeof *KEYS; i++)
        if (key(KEYS[i].key)) send(KEYS[i].seq, (int)strlen(KEYS[i].seq));
    if (key(KEY_TAB) && !ctrl) send("\t", 1);
    if (key(KEY_BACKSPACE)) send(ctrl ? "\027" : "\177", 1);
    if ((ctrl && IsKeyPressed(KEY_V)) || (shift && IsKeyPressed(KEY_INSERT))) {
        paste();
        return;
    }
    for (int k = KEY_A; ctrl && k <= KEY_Z; k++) {
        char c = (char)(k - KEY_A + 1);
        if (key(k)) send(&c, 1);
    }
}

void term_close(void) {
    if (child > 0) {
        kill(-child, SIGHUP);
        for (int i = 0; i < 20 && waitpid(child, NULL, WNOHANG) == 0; i++) usleep(5000);
        if (waitpid(child, NULL, WNOHANG) == 0) {
            kill(-child, SIGKILL);
            waitpid(child, NULL, 0);
        }
    }
    if (master >= 0) close(master);
    master = child = -1;
}
