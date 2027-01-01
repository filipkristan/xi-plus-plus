#include "menu.h"

static const MenuItem NEW_ITEMS[] = {
    {"Untitled file", "Ctrl+N", CMD_NEW, 'u'},
    SEPARATOR,
    {"File...", "", CMD_NEW_FILE, 'f'},
    {"Folder...", "", CMD_NEW_FOLDER, 'o'},
    {"C .c/.h pair...", "", CMD_PAIR, 'c'},
};
static const MenuItem ADD_ITEMS[] = {
    {"File...", "", CMD_NEW_FILE, 'f'},
    {"Folder...", "", CMD_NEW_FOLDER, 'o'},
    {"C .c/.h pair...", "", CMD_PAIR, 'c'},
};
static const MenuItem FOLDER_ITEMS[] = {
    {"New file...", "", CMD_NEW_FILE, 'f'},
    {"New folder...", "", CMD_NEW_FOLDER, 'o'},
    {"New C .c/.h pair...", "", CMD_PAIR, 'c'},
    SEPARATOR,
    {"Rename...", "F2", CMD_RENAME, 'r'},
    {"Delete...", "Delete", CMD_DELETE, 'l'},
    SEPARATOR,
    {"Cut", "Ctrl+X", CMD_CUT, 't'},
    {"Paste", "Ctrl+V", CMD_PASTE, 's'},
    SEPARATOR,
    {"Copy path", "", CMD_COPY_PATH, 'p'},
    {"Copy relative path", "", CMD_COPY_RELATIVE, 'e'},
    SEPARATOR,
    {"Collapse all", "", CMD_COLLAPSE, 'a'},
};
static const MenuItem FILE_ITEMS[] = {
    {"Open", "Enter", CMD_OPEN_ENTRY, 'o'},
    SEPARATOR,
    {"New file...", "", CMD_NEW_FILE, 'f'},
    {"New folder...", "", CMD_NEW_FOLDER, 'n'},
    SEPARATOR,
    {"Rename...", "F2", CMD_RENAME, 'r'},
    {"Delete...", "Delete", CMD_DELETE, 'l'},
    SEPARATOR,
    {"Cut", "Ctrl+X", CMD_CUT, 't'},
    {"Paste", "Ctrl+V", CMD_PASTE, 's'},
    SEPARATOR,
    {"Copy path", "", CMD_COPY_PATH, 'p'},
    {"Copy relative path", "", CMD_COPY_RELATIVE, 'e'},
};
static const MenuItem EMPTY_ITEMS[] = {
    {"New file...", "", CMD_NEW_FILE, 'f'},
    {"New folder...", "", CMD_NEW_FOLDER, 'o'},
    {"New C .c/.h pair...", "", CMD_PAIR, 'c'},
    SEPARATOR,
    {"Paste", "Ctrl+V", CMD_PASTE, 's'},
    SEPARATOR,
    {"Collapse all", "", CMD_COLLAPSE, 'a'},
    {"Refresh", "", CMD_REFRESH, 'r'},
};
static const MenuItem TAB_ITEMS[] = {
    {"Close", "Ctrl+W", CMD_CLOSE, 'c'},
    {"Close others", "", CMD_CLOSE_OTHERS, 'o'},
    {"Close all", "", CMD_CLOSE_ALL, 'a'},
    SEPARATOR,
    {"Copy path", "", CMD_COPY_PATH, 'p'},
    {"Copy relative path", "", CMD_COPY_RELATIVE, 'e'},
    {"Show in file list", "", CMD_REVEAL, 's'},
};
static const MenuItem EDIT_ITEMS[] = {
    {"Cut", "Ctrl+X", CMD_CUT, 't'},
    {"Copy", "Ctrl+C", CMD_COPY, 'c'},
    {"Paste", "Ctrl+V", CMD_PASTE, 'p'},
    {"Select all", "Ctrl+A", CMD_SELECT_ALL, 'a'},
    SEPARATOR,
    {"Toggle comment", "Ctrl+/", CMD_COMMENT, 'm'},
    SEPARATOR,
    {"Find...", "Ctrl+F", CMD_FIND, 'f'},
    {"Go to line...", "Ctrl+G", CMD_GOTO, 'g'},
};

#define ITEMS(a) a, sizeof a / sizeof *a

const Menu POPUPS[POPUP_COUNT] = {
    {"New", ITEMS(NEW_ITEMS), 0},
    {"Add", ITEMS(ADD_ITEMS), 0},
    {"Folder", ITEMS(FOLDER_ITEMS), 0},
    {"File", ITEMS(FILE_ITEMS), 0},
    {"Files", ITEMS(EMPTY_ITEMS), 0},
    {"Tab", ITEMS(TAB_ITEMS), 0},
    {"Edit", ITEMS(EDIT_ITEMS), 0},
};
