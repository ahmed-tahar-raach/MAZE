# MAZE

## Graphical game

The SDL2 graphical version keeps the existing maze and game logic. Use the
buttons or the keyboard to move, undo, show a hint, save, or start a new maze.
Arrow keys or Z/Q/S/D move; U undoes, H shows a hint, W saves, R resumes a
saved game, and N starts a new game. Maze size and door count are adjustable
in the window. The resizable window automatically scales the full maze to fit
and rearranges controls into a compact layout on smaller screens.

Install SDL2 development files, `pkg-config`, and GNU Make, then build and run:

```sh
make gui
./build/maze-gui
```

On Windows, install SDL2 and GNU Make in an environment such as MSYS2, then run
`make gui` and launch `build/maze-gui.exe`. The platform-native console game
remains available with `make console`. The prebuilt Windows GUI and its SDL2
runtime DLL are in the `build` folder.
