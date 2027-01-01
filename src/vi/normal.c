#include "vi_private.h"

static bool simple(App *a, char c, int n) {
    Editor *e = app_doc(a);
    Span here = {{e->cx, e->cy}, {e->cx, e->cy}, false, false};
    int end = len(e, e->cy);
    switch (c) {
    case 'i': case 'a': case 'I': case 'A':
        if (c == 'a' && e->cx < end) e->cx++;
        if (c == 'I') e->cx = line_indent(&e->lines[e->cy]);
        if (c == 'A') e->cx = end;
        vs.insert_count = n;
        vi_start_insert(a);
        return true;
    case 'o': case 'O': vi_open_line(a, c == 'o'); return true;
    case 'v': vi_start_visual(a, VI_VISUAL); return true;
    case 'V': vi_start_visual(a, VI_LINES); return true;
    case 'x': case 's':
        here.to.x = clamp(e->cx + n, 0, end);
        if (here.to.x > here.from.x) vi_operate(a, c == 'x' ? 'd' : 'c', here);
        else if (c == 's') vi_start_insert(a);
        return true;
    case 'X':
        here.to.x = clamp(e->cx - n, 0, end);
        if (here.to.x < here.from.x) vi_operate(a, 'd', here);
        return true;
    case 'D': case 'C':
        here.to.x = end;
        vi_operate(a, c == 'D' ? 'd' : 'c', here);
        return true;
    case 'S': case 'Y':
        here.to.y = clamp(e->cy + n - 1, 0, e->nlines - 1);
        here.lines = true;
        vi_operate(a, c == 'S' ? 'c' : 'y', here);
        return true;
    case '~':
        here.to.x = clamp(e->cx + n, 0, end);
        vi_change_case(e, '~', here.from, here.to);
        e->cx = here.to.x;
        return true;
    case 'J': vi_join(e, n); return true;
    case 'p': case 'P': vi_paste(a, c == 'p', n); return true;
    case 'u': while (n--) undo_undo(e); return true;
    case '.': vi_repeat(a); return true;
    case '/': prompt_start(a, PROMPT_FIND); return true;
    case ':': prompt_start(a, PROMPT_COMMAND); return true;
    }
    return false;
}

static bool visual_command(App *a, char c, int n) {
    Editor *e = app_doc(a);
    bool lines = a->vi_mode == VI_LINES;
    Span s = {{e->ax, e->ay}, {e->cx, e->cy}, lines, true};
    switch (c) {
    case 'v': vi_set_mode(a, lines ? VI_VISUAL : VI_NORMAL); return true;
    case 'V': vi_set_mode(a, lines ? VI_NORMAL : VI_LINES); return true;
    case 'o':
        e->ax = s.to.x, e->ay = s.to.y;
        move_to(e, s.from);
        return true;
    case 'x': vi_operate(a, 'd', s); return true;
    case 's': vi_operate(a, 'c', s); return true;
    case 'd': case 'c': case 'y': case '>': case '<': case '~': case 'u': case 'U': vi_operate(a, c, s); return true;
    case 'J': {
        int y0 = e->ay < e->cy ? e->ay : e->cy, y1 = e->ay < e->cy ? e->cy : e->ay;
        vi_set_mode(a, VI_NORMAL);
        e->cy = y0;
        vi_join(e, y1 - y0 + 1);
        return true;
    }
    case 'p': case 'P': {
        int x0, y0, x1, y1;
        selection_range(e, &x0, &y0, &x1, &y1);
        vi_set_mode(a, VI_NORMAL);
        buffer_delete_range(e, x0, y0, x1, y1);
        vi_paste(a, false, n);
        return true;
    }
    case '/': prompt_start(a, PROMPT_FIND); return true;
    case ':': prompt_start(a, PROMPT_COMMAND); return true;
    }
    return false;
}

static void apply(App *a, char c, Span s) {
    Editor *e = app_doc(a);
    if (!vs.op) {
        bool vertical = c == 'j' || c == 'k' || c == '\n';
        move_to(e, s.to);
        if (vertical) e->cx = clamp(e->want_cx, 0, len(e, e->cy));
        else e->want_cx = c == '$' ? 1 << 30 : e->cx;
        return;
    }
    if ((c == 'w' || c == 'W') && s.to.y > s.from.y && s.to.x <= line_indent(&e->lines[s.to.y])) {
        s.to.y--;
        s.to.x = len(e, s.to.y);
    }
    vi_operate(a, vs.op, s);
}

static void unknown(App *a, char c) {
    app_say(a, "Vi: %c does nothing here", c);
}

static void finish_wait(App *a, char wait, char c, int n) {
    Editor *e = app_doc(a);
    Span s = {{e->cx, e->cy}, {e->cx, e->cy}, false, false};
    if (wait == 'r') {
        if (visual(a)) unknown(a, 'r');
        else vi_replace_chars(e, c, n);
    } else if (wait == 'i' || wait == 'a') {
        if (!vi_object(e, c, wait == 'a', &s)) return;
        if (vs.op) {
            vi_operate(a, vs.op, s);
            return;
        }
        if (s.lines) vi_set_mode(a, VI_LINES), e->selecting = true;
        e->ax = s.from.x;
        e->ay = s.from.y;
        move_to(e, s.to);
        if (!s.lines && e->cx > 0) e->cx--;
    } else if (wait == 'g') {
        if (c == 'g') {
            s.to = (Pos){0, clamp(vs.count || vs.op_count ? n - 1 : 0, 0, e->nlines - 1)};
            s.lines = true;
            apply(a, 'g', s);
            if (!vs.op) vi_to_indent(e, s.to.y);
        } else if (c == 't' || c == 'T') {
            docs_step(a, c == 't' ? 1 : -1);
        } else {
            unknown(a, c);
        }
    } else if (wait == 'z') {
        int above = c == 't' ? 0 : c == 'b' ? e->seen_rows - 1 : e->seen_rows / 2;
        e->top = clamp(e->cy - above, 0, e->nlines - 1);
    } else if (wait == 'Z') {
        if (c == 'Z') prompt_save(a);
        if (c == 'Q') e->dirty = false;
        if (!e->dirty) vi_close_tab(a);
    } else {
        vs.seek_kind = wait;
        vs.seek_char = c;
        s.inclusive = wait == 'f' || wait == 't';
        if (vi_seek(e, wait, c, n, false, &s.to)) apply(a, wait, s);
    }
}

static bool step(App *a, char c) {
    Editor *e = app_doc(a);
    int n = (vs.count ? vs.count : 1) * (vs.op_count ? vs.op_count : 1);
    if (vs.waiting == 'g' && !visual(a) && strchr("uU~", c)) {
        vs.waiting = 0;
        if (vs.op == c) return step(a, c);
        if (!vs.op) {
            vs.op = c;
            vs.op_count = vs.count;
            vs.count = 0;
            return false;
        }
    }
    if (vs.waiting) {
        finish_wait(a, vs.waiting, c, n);
        return true;
    }
    if (isdigit((unsigned char)c) && (c != '0' || vs.count)) {
        vs.count = clamp(vs.count * 10 + c - '0', 0, 99999);
        return false;
    }
    if (strchr("fFtTgzrZ", c) || ((vs.op || visual(a)) && (c == 'i' || c == 'a'))) {
        vs.waiting = c;
        return false;
    }
    if (vs.op && c == vs.op) {
        Span s = {{0, e->cy}, {0, clamp(e->cy + n - 1, 0, e->nlines - 1)}, true, false};
        vi_operate(a, vs.op, s);
        return true;
    }
    if (vs.op == 'c' && (c == 'w' || c == 'W') && class_at(e, e->cx, e->cy, false)) {
        Span s = {{e->cx, e->cy}, {e->cx, e->cy}, false, false};
        vi_object(e, c, false, &s);
        s.from.x = e->cx;
        if (n > 1) {
            s.to.x--;
            while (--n) s.to = vi_end_word(e, s.to, c == 'W');
            s.inclusive = true;
        }
        vi_operate(a, vs.op, s);
        return true;
    }
    Span s = {{e->cx, e->cy}, {e->cx, e->cy}, false, false};
    if (!vs.op && visual(a) && visual_command(a, c, n)) return true;
    if (vi_motion(a, c, n, vs.count || vs.op_count, &s)) {
        apply(a, c, s);
        return true;
    }
    if (!vs.op && !visual(a) && strchr("dcy><", c)) {
        vs.op = c;
        vs.op_count = vs.count;
        vs.count = 0;
        return false;
    }
    if (!vs.op && !visual(a) && simple(a, c, n)) return true;
    if (!strchr("nN*%;,", c)) unknown(a, c);
    return true;
}

void vi_press(App *a, char c) {
    Editor *e = app_doc(a);
    static int version;
    bool idle = !vs.op && !vs.waiting && !vs.count;
    if (idle && !vs.replaying) {
        vs.nrecord = 0;
        vs.recording = !visual(a);
        version = e->version;
        vs.insert_x = e->cx;
        vs.insert_y = e->cy;
    }
    if (!vs.replaying && vs.nrecord < RECORD_MAX) vs.record[vs.nrecord++] = c;
    int id = e->id, pending = (int)strlen(a->vi_pending);
    if (pending < (int)sizeof a->vi_pending - 1) snprintf(a->vi_pending + pending, 2, "%c", c);
    if (!step(a, c)) return;
    vi_reset_command(a);
    if (app_doc(a)->id != id || vs.replaying) return;
    if (a->vi_mode == VI_INSERT || c == 'u' || c == '.') return;
    if (vs.recording && e->version != version) memcpy(vs.last_change, vs.record, vs.nlast = vs.nrecord);
}
