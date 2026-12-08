# MAZE

MAZE includes a C console game and an SDL2 graphical game. The GUI supports
resizing: the full maze scales to fit, and its controls rearrange on smaller
windows.

## Run a prebuilt version

Prebuilt executables are already included in `build/`, so you can play without
installing a compiler or build tools:

```sh
./build/maze-gui
./build/maze
```

On Windows, run `build/maze-gui.exe` or `build/maze.exe`. The Windows GUI's
`SDL2.dll` is included in `build/`. The Linux GUI requires the SDL2 runtime
library; the console game has no SDL2 runtime dependency.

## Linux (Ubuntu/Debian)

1. Install the compiler, Make, `pkg-config`, and SDL2 development files:

   ```sh
   sudo apt update
   sudo apt install -y build-essential pkg-config libsdl2-dev
   ```

2. From the project directory, build both versions:

   ```sh
   make
   ```

3. Run either game:

   ```sh
   ./build/maze-gui
   ./build/maze
   ```

## Windows (MSYS2 UCRT64)

1. Install [MSYS2](https://www.msys2.org/), then open the **UCRT64** terminal.
2. Update the MSYS2 packages:

   ```sh
   pacman -Syu
   ```

   If the update asks you to close the terminal, reopen UCRT64 and run
   `pacman -Syu` again.
3. Install the compiler, Make, `pkg-config`, and SDL2:

   ```sh
   pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
   ```

4. In the UCRT64 terminal, go to the project directory and build both versions:

   ```sh
   make
   ```

5. Run either game:

   ```sh
   ./build/maze-gui.exe
   ./build/maze.exe
   ```

The Windows GUI build copies `SDL2.dll` into `build/` so it can find the SDL2
runtime when launched.

## Build targets

Run these commands from the project directory:

```sh
make console  # Build only the console game
make gui      # Build only the graphical game
make clean    # Remove generated executables and the copied SDL2.dll
```

The GUI accepts arrow keys or Z/Q/S/D to move, U to undo, H for a hint, W to
save, R to resume a saved game, and N to start a new game. Maze size and door
count can also be adjusted with the on-screen controls.

Hints use a state-aware shortest-path search that considers collected keys,
locked and already-opened doors, and uncollected keys.
