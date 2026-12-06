CC = gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra
SDL2_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL2_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null)

ifeq ($(OS),Windows_NT)
CONSOLE_BIN = build/maze.exe
GUI_BIN = build/maze-gui.exe
GUI_RUNTIME = build/SDL2.dll
SDL2_DLL ?= $(shell pkg-config --variable=prefix sdl2 2>/dev/null)/bin/SDL2.dll
else
CONSOLE_BIN = build/maze
GUI_BIN = build/maze-gui
GUI_RUNTIME =
endif

CORE_SOURCES = maze.c datastruc.c
HEADERS = maze.h datastruct.h

.PHONY: all console gui clean

all: console gui

console: $(CONSOLE_BIN)

gui: $(GUI_BIN) $(GUI_RUNTIME)

build:
	mkdir -p build

$(CONSOLE_BIN): $(CORE_SOURCES) $(HEADERS) | build
	$(CC) $(CFLAGS) $(CORE_SOURCES) -o $@

$(GUI_BIN): gui.c $(CORE_SOURCES) $(HEADERS) | build
	@test -n "$(SDL2_LIBS)" || { echo "SDL2 development files are required (pkg-config sdl2)."; exit 1; }
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -DMAZE_GUI gui.c $(CORE_SOURCES) $(SDL2_LIBS) -o $@

ifneq ($(GUI_RUNTIME),)
$(GUI_RUNTIME): | build
	@test -f "$(SDL2_DLL)" || { echo "SDL2.dll was not found; set SDL2_DLL to its path."; exit 1; }
	cp "$(SDL2_DLL)" "$@"
endif

clean:
	rm -f build/maze build/maze.exe build/maze-gui build/maze-gui.exe build/SDL2.dll
