<p align="center"><img src="assets/logo.svg" width="128" alt="xi++ logo"></p>

# xi++

A small, fast IDE for C, written in C99 on top of raylib.

![xi++](assets/screenshot.png)

## Build

```sh
make
./build/xi++ [file or folder]
```

Needs a C compiler and X11 on Linux. raylib is bundled.

## Code checks

Before every build, xi++ flags common C mistakes in the Errors panel (`F8` steps through them):

- memory leaks and unclosed files
- uninitialized, unused variables and unused functions
- use after free and double free
- missing `NULL` checks
- returned addresses of locals
- unsafe string functions (`gets`, `strcpy` into small buffers)
- `=` where `==` was meant

**Run with sanitizers** builds with `-fsanitize=address,undefined` and points runtime errors at the exact line. Toggle any check in **Settings** (`Alt+T`).

## Keys

| Keys | Action |
| --- | --- |
| `F5` / `F7` | Build and run / build |
| `F8` | Next problem |
| `Ctrl+O` | Open a file |
| `Ctrl+F` / `Ctrl+G` | Find / go to line |
| `F2` | Vi mode |
| `` Ctrl+` `` | Terminal |
| `F1` | All shortcuts |

## The name

**xi** is one letter from **vi**, and in Roman numerals xi (11) beats vi (6). **++** is C's increment operator.
