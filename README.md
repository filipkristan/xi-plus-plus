<p align="center"><img src="assets/logo.svg" width="128" alt="xi++ logo"></p>

# xi++

![xi++](assets/screenshot.png)

A small, fast IDE for C, written in C99 on top of raylib.

## The name

**xi** is one letter away from **vi**, the classic Unix editor, and as Roman numerals xi (11) is a bigger vi (6). The **++** is C's increment operator. Together: vi, levelled up, the C way.

## Code checks

Before every C build, xi++ scans the code for obvious mistakes. Anything it finds shows up as a warning in the Errors panel and in the Output log, and F8 steps through them. The build still runs.

| Check | Finds |
| --- | --- |
| Memory leaks | `malloc`, `calloc`, `realloc`, `strdup` memory that is never freed or is overwritten first; `fopen`, `popen` and `opendir` handles that are never closed |
| Uninitialized variables | Local variables read before they are given a value |
| Unused variables | Local variables that are never used |
| Unused functions | `static` functions that are never called, and in a program, non-`static` functions that are never called and not declared in a header |
| Use after free | Memory used or freed again after `free`, and files used after `fclose` |
| Missing NULL checks | `malloc` or `fopen` results used before checking them for `NULL` |
| Returned local addresses | `return &x;` or `return buf;` where `x` or `buf` lives inside the function |
| Unsafe string functions | `gets`, and `strcpy`, `strcat` or `sprintf` into a fixed-size local array |
| `=` in conditions | `if (a = b)` where `==` was probably meant |

These are quick text checks, not a full compiler, so they can miss things and sometimes flag correct code.

**Run with sanitizers** builds single-file C programs with `-fsanitize=address,undefined`. When the program runs, real memory errors, leaks and undefined behaviour are caught as they happen, and each one shows up in the Errors panel at the line that caused it. Project builds (Makefile and others) use their own flags.

Turn each check on or off in the **Settings** menu (`Alt+T`). They are all on by default.

## Keyboard shortcuts

Press **F1** in the app to see this list.

### Files

| Keys | What it does |
| --- | --- |
| `Ctrl+N` | New file |
| `Ctrl+Shift+N` | New C .c/.h pair |
| `Ctrl+O` | Open a file |
| `Ctrl+S` | Save |
| `Ctrl+Shift+S` | Save as |
| `Ctrl+W` | Close the tab |
| `Ctrl+Tab` | Next tab |
| `Ctrl+Shift+Tab` | Previous tab |

### Text size

| Keys | What it does |
| --- | --- |
| `Ctrl+=` | Larger text |
| `Ctrl+-` | Smaller text |
| `Ctrl+0` | Reset the text size |

### Search

| Keys | What it does |
| --- | --- |
| `Ctrl+F` | Find |
| `F3` | Find next |
| `Shift+F3` | Find previous |
| `Ctrl+G` | Go to line |

### Editing

| Keys | What it does |
| --- | --- |
| `Ctrl+Z` | Undo |
| `Ctrl+Y` | Redo |
| `Ctrl+X` | Cut |
| `Ctrl+C` | Copy |
| `Ctrl+V` | Paste |
| `Ctrl+D` | Duplicate the line |
| `Ctrl+/` | Toggle comment |
| `Tab` | Indent |
| `Shift+Tab` | Unindent |
| `Alt+Up/Down` | Move the line |
| `Ctrl+Backspace` | Delete the word before |
| `Ctrl+Delete` | Delete the word after |

### Moving

| Keys | What it does |
| --- | --- |
| `Ctrl+Left/Right` | Jump by word |
| `Ctrl+Home/End` | Start or end of the file |
| `Shift+arrows` | Select text |
| `Ctrl+A` | Select all |

### Building

| Keys | What it does |
| --- | --- |
| `F5` | Build and run |
| `F7` | Build |
| `Shift+F5` | Stop |
| `F8` | Next problem |
| `Shift+F8` | Previous problem |

### Window

| Keys | What it does |
| --- | --- |
| `F1` | This list |
| `F2` | Vi mode on or off |
| `` Ctrl+` `` | Terminal |
| `F6` | Next area |
| `F10` | Menus |
| `Shift+F10` | Right-click menu |
| `Esc` | Return to the editor |

### File list

| Keys | What it does |
| --- | --- |
| `Enter` | Open |
| `F2` | Rename |
| `Delete` | Delete |
| `Ctrl+X` | Cut |
| `Ctrl+V` | Paste, moving it there |
