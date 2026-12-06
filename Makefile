CC = gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra
SDL2_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL2_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null)

ifeq ($(OS),Windows_NT)
CONSOLE_BIN = build/maze.exe
GUI_BIN = build/maze-gui.exe
else
CONSOLE_BIN = build/maze
GUI_BIN = build/maze-gui
endif

CORE_SOURCES = maze.c datastruc.c
HEADERS = maze.h datastruct.h

.PHONY: all console gui clean

all: console gui

console: $(CONSOLE_BIN)

gui: $(GUI_BIN)

build:
	mkdir -p build

$(CONSOLE_BIN): $(CORE_SOURCES) $(HEADERS) | build
	$(CC) $(CFLAGS) $(CORE_SOURCES) -o $@

$(GUI_BIN): gui.c $(CORE_SOURCES) $(HEADERS) | build
	@test -n "$(SDL2_LIBS)" || { echo "SDL2 development files are required (pkg-config sdl2)."; exit 1; }
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -DMAZE_GUI gui.c $(CORE_SOURCES) $(SDL2_LIBS) -o $@

clean:
	rm -f build/maze build/maze.exe build/maze-gui build/maze-gui.exe
