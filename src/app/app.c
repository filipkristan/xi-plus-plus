#include <stdarg.h>
#include <stdio.h>
#include "app.h"

Editor *app_doc(const App *a) {
    return a->docs[a->active];
}

void app_say(App *a, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(a->message, sizeof a->message, format, args);
    va_end(args);
}
