#include "render_private.h"
#include "util.h"

void draw_tools(const App *a, const View *v) {
    for (int i = 0; i < TOOL_COUNT; i++) {
        const Tool *tool = &TOOLS[i];
        Rectangle r = view_tool(i);
        bool run = tool->cmd == CMD_RUN, off = !view_tool_enabled(a, i);
        Color color = run ? theme->on_accent : off ? theme->faint : tool->cmd == CMD_STOP ? theme->red : theme->dim;
        if (run) ui_rounded(r, RADIUS, theme->accent);
        else if (!off && ui_hovers(a, r)) ui_rounded(r, RADIUS, theme->hover);
        if (tool->cmd == CMD_VI) {
            if (a->vi) ui_bordered(r, RADIUS, theme->select, theme->accent);
            DrawCircleV((Vector2){r.x + 18, ui_middle(r)}, 4, a->vi ? theme->accent : theme->faint);
            if (a->vi) color = theme->ink;
        }
        if (a->focus == FOCUS_TOOLS && a->focus_item == i) ui_ring(ui_focus_rect(r));
        icon_draw(tool->cmd, tool->label ? r.x + 18 : r.x + r.width / 2, ui_middle(r), color);
        if (tool->label) ui_text(run ? v->bold : v->ui, tool->label, r.x + 32, ui_middle(r), color);
    }

    bool active = a->prompt == PROMPT_FIND;
    ui_bordered(v->find, RADIUS, theme->edit, active ? theme->accent : theme->edge);
    if (a->focus == FOCUS_TOOLS && a->focus_item == TOOL_COUNT) ui_ring(ui_focus_rect(v->find));
    icon_draw(CMD_FIND, v->find.x + 18, ui_middle(v->find), theme->dim);
    float x = v->find.x + 34;
    if (!active) {
        ui_text(v->ui, "Find", x, ui_middle(v->find), theme->dim);
        ui_text_right(v, "Ctrl+F", v->find.x + v->find.width - 12, ui_middle(v->find), theme->faint);
        return;
    }
    int fit = (int)((v->find.width - 48) / v->ui_cw), skip = a->input_cursor > fit ? a->input_cursor - fit : 0;
    char shown[512];
    snprintf(shown, sizeof shown, "%.*s", fit, a->input + skip);
    ui_selection(a, v, x - skip * v->ui_cw, ui_middle(v->find));
    ui_text(v->ui, shown, x, ui_middle(v->find), theme->ink);
    ui_caret(a, v, x - skip * v->ui_cw, ui_middle(v->find));
}

void draw_files(const App *a, const View *v) {
    if (!a->show_files) return;
    DrawRectangleRec(v->files, theme->face);
    const char *slash = strrchr(a->root, '/');
    ui_clip((Rectangle){v->files.x, v->files.y, v->files.width - 72, v->files.height});
    ui_text(v->bold, slash && slash[1] ? slash + 1 : a->root, v->files.x + 18, v->files.y + 20, theme->dim);
    EndScissorMode();
    Rectangle add = view_create(v), fold = view_collapse(v);
    bool adding = a->menu == MENU_COUNT + 1 + POPUP_ADD;
    if (adding || ui_hovers(a, add)) ui_rounded(add, 4, theme->hover);
    if (ui_hovers(a, fold)) ui_rounded(fold, 4, theme->hover);
    if (a->focus == FOCUS_FILES && a->focus_item == -1) ui_ring(add);
    if (a->focus == FOCUS_FILES && a->focus_item == -2) ui_ring(fold);
    icon_draw(CMD_CREATE, add.x + add.width / 2, ui_middle(add), theme->accent);
    icon_draw(CMD_COLLAPSE, fold.x + fold.width / 2, ui_middle(fold), theme->dim);

    ui_clip((Rectangle){v->files.x, v->files.y + FILES_HEADER, v->files.width, v->files.height - FILES_HEADER});
    for (int i = a->files_top; i < a->nentries; i++) {
        const Entry *entry = &a->entries[i];
        Rectangle r = view_file(a, v, i);
        if (r.y > v->files.y + v->files.height) break;
        char real[1600];
        snprintf(real, sizeof real, "%s/%s", a->root, entry->path);
        float x = r.x + 26 + entry->depth * 16;
        if (strcmp(real, app_doc(a)->real) == 0 || (entry->dir && strcmp(entry->path, a->selected) == 0))
            ui_rounded(r, RADIUS, theme->select);
        else if (ui_hovers(a, r)) ui_rounded(r, RADIUS, theme->hover);
        bool aimed = a->menu > MENU_COUNT && strcmp(a->target, entry->path) == 0;
        if (i != v->rename_at && (aimed || (a->focus == FOCUS_FILES && a->focus_item == i))) ui_ring(r);
        if (a->prompt == PROMPT_DELETE && ui_deleting(a, entry->path)) ui_outline(r, theme->red);
        if (entry->dir && strcmp(entry->path, a->drop) == 0) ui_outline(r, theme->accent);
        if (entry->dir) icon_arrow(x - 13, ui_middle(r), entry->open, theme->dim);
        bool cut = strcmp(entry->path, a->cut) == 0 || strcmp(entry->path, a->dragging) == 0;
        if (i != v->rename_at) ui_text(v->ui, entry->name, x, ui_middle(r), cut ? theme->faint : theme->ink);
        int problem = entry->dir ? PROBLEM_NONE : problems_at(a, real, -1);
        if (problem) DrawCircleV((Vector2){r.x + r.width - 12, ui_middle(r)}, 4, ui_problem_color(problem));
    }
    draw_inline(a, v);
    EndScissorMode();
    if (strcmp(a->drop, ".") == 0) ui_outline(v->files, theme->accent);
    ui_rule(v->files.x + v->files.width - 1, v->files.y, 1, v->files.height);
}

void draw_drag(const App *a, const View *v) {
    if (!a->dragging[0]) return;
    Vector2 m = GetMousePosition();
    const char *name = path_base(a->dragging);
    char text[1100];
    if (a->drop[0]) snprintf(text, sizeof text, "Move %s to %s", name, strcmp(a->drop, ".") == 0 ? "the project folder" : a->drop);
    else snprintf(text, sizeof text, "%s", name);
    Rectangle r = {m.x + 14, m.y + 10, strlen(text) * v->ui_cw + 20, ROW_HEIGHT};
    ui_bordered(r, RADIUS, theme->popup, a->drop[0] ? theme->accent : theme->edge);
    ui_text(v->ui, text, r.x + 10, ui_middle(r), a->drop[0] ? theme->ink : theme->dim);
}

void draw_tabs(const App *a, const View *v) {
    DrawRectangleRec(v->tabs, theme->face);
    ui_clip(v->tabs);
    ui_rule(v->tabs.x, v->tabs.y + v->tabs.height - 1, v->tabs.width, 1);
    for (int i = 0; i < a->ndocs; i++) {
        const Editor *e = a->docs[i];
        Rectangle r = view_tab(a, v, i), close = view_tab_close(a, v, i);
        bool active = i == a->active, over = ui_hovers(a, close);
        if (active) {
            DrawRectangleRec(r, theme->edit);
            DrawRectangle((int)r.x, (int)r.y, (int)r.width, 2, theme->accent);
            if (a->focus == FOCUS_TABS) ui_ring(r);
        }
        if (a->menu > MENU_COUNT && a->target_tab == i) ui_ring(r);
        ui_rule(r.x + r.width - 1, r.y, 1, r.height);
        ui_text(v->ui, view_doc_name(e), r.x + 18, ui_middle(r), active ? theme->ink : theme->dim);
        if (over) ui_rounded(close, 4, theme->hover);
        Vector2 c = {close.x + close.width / 2, ui_middle(close)};
        if (e->dirty && !over) DrawCircleV(c, 4, active ? theme->ink : theme->dim);
        else icon_cross(c.x, c.y, 3.5f, theme->dim);
    }
    EndScissorMode();
}

void draw_menu(const App *a, const View *v) {
    for (int i = 0; i < MENU_COUNT; i++) {
        Rectangle r = menu_title_rect(v, i);
        if (a->menu == i + 1 || ui_hovers(a, r)) ui_rounded(r, RADIUS, theme->hover);
        ui_text(v->ui, MENUS[i].name, r.x + 10, ui_middle(r), theme->ink);
        ui_underline(v, MENUS[i].name, (char)tolower(MENUS[i].hot), r.x + 10, ui_middle(r));
    }
    if (!a->menu) return;
    const Menu *menu = menu_current(a);
    ui_bordered(menu_box(a, v), 8, theme->popup, theme->edge);
    for (int i = 0; i < menu->count; i++) {
        const MenuItem *item = &menu->items[i];
        Rectangle r = menu_item(a, v, i);
        if (!item->label) {
            ui_rule(r.x + 6, ui_middle(r), r.width - 12, 1);
            continue;
        }
        if (i == a->menu_item) ui_rounded(r, 4, theme->select);
        if (menu_checked(a, item->cmd)) DrawCircleV((Vector2){r.x + 11, ui_middle(r)}, 3, theme->accent);
        ui_text(v->ui, item->label, r.x + 22, ui_middle(r), theme->ink);
        ui_underline(v, item->label, item->hot, r.x + 22, ui_middle(r));
        ui_text_right(v, menu_hint(a, item), r.x + r.width - 10, ui_middle(r), theme->dim);
    }
}

void draw_about(const App *a, const View *v) {
    static const char *LINES[] = {
        "A small IDE for C, built with raylib.",
        "Set in JetBrains Mono.",
        "Press any key to close",
    };
    if (a->about != ABOUT_APP) return;
    Rectangle r = {(v->width - 460) / 2, (v->height - 170) / 2, 460, 170};
    ui_bordered(r, 10, theme->popup, theme->edge);
    ui_text(v->bold, "xi++", r.x + (r.width - 4 * v->ui_cw) / 2, r.y + 34, theme->accent);
    for (int i = 0; i < 3; i++) {
        float x = r.x + (r.width - strlen(LINES[i]) * v->ui_cw) / 2;
        ui_text(v->ui, LINES[i], x, r.y + 70 + i * 28, i < 2 ? theme->ink : theme->dim);
    }
}
