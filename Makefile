CC      ?= cc
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra
RAYLIB  := raylib
LDLIBS  := $(RAYLIB)/lib/libraylib.a -lm -lpthread -ldl -lX11

BUILD   := build
SRC     := $(shell find src -name '*.c')
HDR     := $(shell find src -name '*.h')
INC     := $(addprefix -I,$(shell find src -type d)) -I$(RAYLIB)/include
BIN     := $(BUILD)/xi++

$(BIN): $(SRC) $(HDR) $(wildcard fonts/*.ttf) assets/logo.png $(RAYLIB)/include/raylib.h | $(BUILD)
	$(CC) $(CFLAGS) $(INC) -o $@ $(SRC) $(LDLIBS)

$(BUILD):
	mkdir -p $@

run: $(BIN)
	./$(BIN) $(ARGS)

clean:
	rm -rf $(BUILD)

.PHONY: run clean
