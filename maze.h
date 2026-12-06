#ifndef MAZE_H
#define MAZE_H

#include "datastruct.h"

#define MIN_SIZE   7
#define MAX_SIZE   51
#define MAX_DOORS  5
#define SAVE_FILE  "save.txt"

/* Cell symbols */
#define WALL   '#'
#define OPEN   '.'
#define START  'S'
#define EXIT   'E'
#define DOOR   'D'
#define KEY    'K'


typedef struct { int r, c; } Point;

/* One move of the history (enough information to undo it) */
typedef struct {
    Point pos;        /* cell entered */
    char  before;     /* what the cell contained before (door / key / open) */
    int   keysBefore; /* keys held before the move */
} Step;

typedef struct {
    char **g;         /* rows x cols grid */
    int rows, cols;
    Point start, exit;
} Maze;

typedef struct {
    Point pos;
    int keys, moves;
} Player;

typedef struct {
    Maze maze;
    Player player;
    Stack history;    /* stack of Step */
             /* 0 = full maze visible (default), N = visibility radius */
} Game;
/* Maze */
void freeMaze(Maze *m);
int  generateMaze(Maze *m, int rows, int cols, int nDoors);

/* Game */
int  newGame(Game *g, int size, int nDoors);
void endGame(Game *g);
int  movePlayer(Game *g, char dir);
int  undoMove(Game *g);
int  hint(const Maze *m, Point from, Point *next);
int  saveGame(const char *file, const Game *g);
int  loadGame(const char *file, Game *g);
void play(Game *g);

#endif
