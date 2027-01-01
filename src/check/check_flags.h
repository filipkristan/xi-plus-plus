#ifndef CHECK_FLAGS_H
#define CHECK_FLAGS_H

enum {
    CHECK_LEAKS = 1,
    CHECK_UNINIT = 2,
    CHECK_UNUSED_VARS = 4,
    CHECK_UNUSED_FUNCS = 8,
    CHECK_FREES = 16,
    CHECK_NULLS = 32,
    CHECK_LOCALS = 64,
    CHECK_STRINGS = 128,
    CHECK_ASSIGN = 256,
    CHECK_SANITIZE = 512,
    CHECK_ALL = 1023,
};

#define CHECK_KINDS 10

typedef struct {
    const char *name, *what;
    int flag;
} CheckSetting;

extern const CheckSetting CHECK_SETTINGS[CHECK_KINDS];

#endif
