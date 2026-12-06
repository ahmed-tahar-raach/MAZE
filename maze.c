#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "maze.h"

static const int DR[4] = {1, 0, -1, 0};
static const int DC[4] = {0, 1, 0, -1};

static int inside(const Maze *m, int r, int c) {
    return r >= 0 && r < m->rows && c >= 0 && c < m->cols;
}

/* =====================  MAZE: memory  ===================== */

void freeMaze(Maze *m) {
    if (!m->g) return;
    for (int i = 0; i < m->rows; i++) free(m->g[i]);
    free(m->g);
    m->g = NULL;
}

/* Allocates a grid filled with walls */
static int allocGrid(Maze *m, int rows, int cols) {
    m->rows = rows; m->cols = cols;
    m->g = calloc(rows, sizeof(char *));
    if (!m->g) return 0;
    for (int i = 0; i < rows; i++) {
        m->g[i] = malloc(cols + 1);
        if (!m->g[i]) { freeMaze(m); return 0; }
        memset(m->g[i], WALL, cols);
        m->g[i][cols] = '\0';
    }
    return 1;
}

/* =====================  MAZE: BFS tools  ===================== */

/* BFS from `from`. Fills par[] (parent of each cell) and vis[] (reached).
   vis must be zeroed by the caller. If blockDoors, doors count as walls. */
static int bfs(const Maze *m, Point from, int blockDoors, Point *par, char *vis) {
    int C = m->cols;
    Queue q;
    Point cur;
    queueInit(&q, sizeof(Point));
    vis[from.r * C + from.c] = 1;
    par[from.r * C + from.c] = (Point){-1, -1};
    if (!enqueue(&q, &from)) return 0;

    while (dequeue(&q, &cur)) {
        for (int d = 0; d < 4; d++) {
            Point nx = {cur.r + DR[d], cur.c + DC[d]};
            if (!inside(m, nx.r, nx.c)) continue;
            char ch = m->g[nx.r][nx.c];
            if (ch == WALL || (blockDoors && ch == DOOR)) continue;
            if (vis[nx.r * C + nx.c]) continue;
            vis[nx.r * C + nx.c] = 1;
            par[nx.r * C + nx.c] = cur;
            if (!enqueue(&q, &nx)) { queueClear(&q); return 0; }
        }
    }
    return 1;
}

/* Rebuilds the path from -> to using parents. Returns its length (0 if unreachable). */
static int buildPath(const Maze *m, Point to, const Point *par, const char *vis, Point *path) {
    int C = m->cols, n = 0;
    if (!vis[to.r * C + to.c]) return 0;
    for (Point p = to; p.r != -1; p = par[p.r * C + p.c]) n++;
    int i = n - 1;
    for (Point p = to; p.r != -1; p = par[p.r * C + p.c]) path[i--] = p;
    return n;
}

/* =====================  MAZE: generation  ===================== */

/* Recursive backtracker, iterative version with an explicit stack.
   The result is a "perfect maze": every cell is reachable. */
static int carve(Maze *m) {
    Stack st;
    Point cur = {1, 1};
    stackInit(&st, sizeof(Point));
    m->g[1][1] = OPEN;
    if (!stackPush(&st, &cur)) return 0;

    while (stackPeek(&st, &cur)) {
        int dirs[4], n = 0;
        for (int d = 0; d < 4; d++) {              /* unvisited cells 2 steps away */
            int nr = cur.r + 2 * DR[d], nc = cur.c + 2 * DC[d];
            if (nr > 0 && nr < m->rows - 1 && nc > 0 && nc < m->cols - 1
                && m->g[nr][nc] == WALL)
                dirs[n++] = d;
        }
        if (n == 0) { stackPop(&st, NULL); continue; }   /* dead end: backtrack */

        int d = dirs[rand() % n];
        m->g[cur.r + DR[d]][cur.c + DC[d]] = OPEN;       /* knock the wall down */
        Point nx = {cur.r + 2 * DR[d], cur.c + 2 * DC[d]};
        m->g[nx.r][nx.c] = OPEN;
        if (!stackPush(&st, &nx)) { stackClear(&st); return 0; }
    }
    return 1;
}

/* Puts doors on the unique S->E path, then keys in the region reachable
   from S without crossing a door. Keeps the maze solvable. */
static int placeDoorsAndKeys(Maze *m, int wanted) {
    int N = m->rows * m->cols, C = m->cols;
    Point *par = malloc(N * sizeof(Point));
    Point *path = malloc(N * sizeof(Point));
    Point *cand = malloc(N * sizeof(Point));
    char *vis = calloc(N, 1);
    Point doors[MAX_DOORS];
    int ok = 0, nd = 0, L = 0, c = 0, last = 0;

    if (!par || !path || !cand || !vis) goto end;
    if (!bfs(m, m->start, 0, par, vis)) goto end;
    L = buildPath(m, m->exit, par, vis, path);
    ok = 1;                                     /* from now on, nothing can fail */

    if (wanted > MAX_DOORS) wanted = MAX_DOORS;
    if (wanted <= 0 || L < 8) goto end;

    for (int i = 0; i < wanted; i++) {          /* spread the doors along the path */
        int idx = (i + 1) * (L - 1) / (wanted + 1);
        if (idx < 2 || idx >= L - 1 || (nd > 0 && idx <= last)) continue;
        doors[nd++] = path[idx];
        m->g[path[idx].r][path[idx].c] = DOOR;
        last = idx;
    }
    if (nd == 0) goto end;

    memset(vis, 0, N);                          /* region before the first door */
    if (!bfs(m, m->start, 1, par, vis)) {
        for (int j = 0; j < nd; j++) m->g[doors[j].r][doors[j].c] = OPEN;
        goto end;
    }
    for (int i = 0; i < m->rows; i++)
        for (int j = 0; j < m->cols; j++)
            if (vis[i * C + j] && m->g[i][j] == OPEN) cand[c++] = (Point){i, j};

    if (c < nd) {                               /* not enough room for the keys */
        for (int j = c; j < nd; j++) m->g[doors[j].r][doors[j].c] = OPEN;
        nd = c;
    }
    for (int k = 0; k < nd; k++) {              /* random key positions */
        int j = k + rand() % (c - k);
        Point t = cand[k]; cand[k] = cand[j]; cand[j] = t;
        m->g[cand[k].r][cand[k].c] = KEY;
    }
end:
    free(par); free(path); free(cand); free(vis);
    return ok;
}

int generateMaze(Maze *m, int rows, int cols, int nDoors) {
    if (rows < MIN_SIZE) rows = MIN_SIZE;
    if (cols < MIN_SIZE) cols = MIN_SIZE;
    if (rows > MAX_SIZE) rows = MAX_SIZE;
    if (cols > MAX_SIZE) cols = MAX_SIZE;
    if (rows % 2 == 0) rows--;                  /* sizes must be odd */
    if (cols % 2 == 0) cols--;

    memset(m, 0, sizeof *m);
    if (!allocGrid(m, rows, cols)) return 0;
    if (!carve(m)) { freeMaze(m); return 0; }

    m->start = (Point){1, 1};
    m->exit  = (Point){rows - 2, cols - 2};
    m->g[m->start.r][m->start.c] = START;
    m->g[m->exit.r][m->exit.c]   = EXIT;

    if (!placeDoorsAndKeys(m, nDoors)) { freeMaze(m); return 0; }
    return 1;
}

/* =====================  GAME logic  ===================== */

int newGame(Game *g, int size, int nDoors) {
    memset(g, 0, sizeof *g);
    stackInit(&g->history, sizeof(Step));
    if (!generateMaze(&g->maze, size, size, nDoors)) return 0;
    g->player.pos = g->maze.start;
    Step s = {g->maze.start, START, 0};
    if (!stackPush(&g->history, &s)) { freeMaze(&g->maze); return 0; }
    return 1;
}

void endGame(Game *g) {
    stackClear(&g->history);
    freeMaze(&g->maze);
}

/* returns 1 = moved, 0 = wall / out of bounds, -1 = locked door */
int movePlayer(Game *g, char dir) {
    Maze *m = &g->maze;
    Player *p = &g->player;
    int dr = 0, dc = 0;
    switch (dir) {
        case 'Z': dr = -1; break;
        case 'S': dr =  1; break;
        case 'Q': dc = -1; break;
        case 'D': dc =  1; break;
        default: return 0;
    }
    int nr = p->pos.r + dr, nc = p->pos.c + dc;
    if (!inside(m, nr, nc)) return 0;
    char c = m->g[nr][nc];
    if (c == WALL) return 0;
    if (c == DOOR && p->keys == 0) return -1;

    Step s = {{nr, nc}, c, p->keys};
    if (!stackPush(&g->history, &s)) return 0;

    if (c == DOOR) { p->keys--; m->g[nr][nc] = OPEN; }   /* door opens */
    if (c == KEY)  { p->keys++; m->g[nr][nc] = OPEN; }   /* key picked up */
    p->pos = (Point){nr, nc};
    p->moves++;
    return 1;
}

int undoMove(Game *g) {
    if (stackSize(&g->history) <= 1) return 0;           /* only the start is left */
    Step s, prev;
    stackPop(&g->history, &s);
    stackPeek(&g->history, &prev);
    g->maze.g[s.pos.r][s.pos.c] = s.before;              /* restore door / key */
    g->player.keys = s.keysBefore;
    g->player.pos = prev.pos;
    g->player.moves--;
    return 1;
}

/* Next cell on the shortest path from `from` to the exit */
int hint(const Maze *m, Point from, Point *next) {
    int N = m->rows * m->cols, found = 0;
    Point *par = malloc(N * sizeof(Point));
    Point *path = malloc(N * sizeof(Point));
    char *vis = calloc(N, 1);
    if (par && path && vis && bfs(m, from, 0, par, vis)) {
        int L = buildPath(m, m->exit, par, vis, path);
        if (L >= 2) { *next = path[1]; found = 1; }
    }
    free(par); free(path); free(vis);
    return found;
}

/* =====================  Display  ===================== */

#ifndef MAZE_GUI
static void show(const Maze *m, const Player *p) {
    for (int i = 0; i < m->rows; i++) {
        for (int j = 0; j < m->cols; j++) {
            if (i == p->pos.r && j == p->pos.c)
                putchar('@');
            else
                putchar(m->g[i][j]);
            putchar(' ');
        }
        putchar('\n');
    }
}
#endif

/* =====================  Save / load  ===================== */

int saveGame(const char *file, const Game *g) {
    FILE *f = fopen(file, "w");
    if (!f) return 0;
    const Maze *m = &g->maze;
    int n = stackSize(&g->history);
    Step *arr = malloc(n * sizeof(Step));
    if (!arr) { fclose(f); return 0; }
    stackToArray(&g->history, arr);                      /* top first */

    fprintf(f, "%d %d\n", m->rows, m->cols);
    for (int i = 0; i < m->rows; i++) fprintf(f, "%s\n", m->g[i]);
    fprintf(f, "%d %d %d %d\n", g->player.pos.r, g->player.pos.c,
            g->player.keys, g->player.moves);
    fprintf(f, "%d\n", n);
    for (int i = 0; i < n; i++)
        fprintf(f, "%d %d %c %d\n", arr[i].pos.r, arr[i].pos.c,
                arr[i].before, arr[i].keysBefore);
    free(arr);
    return fclose(f) == 0;
}

/* Reads "rows cols" + grid. Checks size, symbols, exactly one S and one E. */
static int readGrid(FILE *f, Maze *m) {
    char buf[256];
    int rows, cols, hasS = 0, hasE = 0;
    memset(m, 0, sizeof *m);
    if (fscanf(f, "%d %d", &rows, &cols) != 2) return 0;
    if (rows < MIN_SIZE || rows > MAX_SIZE || cols < MIN_SIZE || cols > MAX_SIZE) return 0;
    if (!allocGrid(m, rows, cols)) return 0;
    for (int i = 0; i < rows; i++) {
        if (fscanf(f, "%255s", buf) != 1 || (int)strlen(buf) != cols) { freeMaze(m); return 0; }
        for (int j = 0; j < cols; j++) {
            if (!strchr("#.SEDK", buf[j])) { freeMaze(m); return 0; }
            if (buf[j] == START) { m->start = (Point){i, j}; hasS++; }
            if (buf[j] == EXIT)  { m->exit  = (Point){i, j}; hasE++; }
        }
        memcpy(m->g[i], buf, cols);
    }
    if (hasS != 1 || hasE != 1) { freeMaze(m); return 0; }
    return 1;
}

int loadGame(const char *file, Game *g) {
    FILE *f = fopen(file, "r");
    int n = 0;
    Step *arr = NULL;
    memset(g, 0, sizeof *g);
    stackInit(&g->history, sizeof(Step));
    if (!f) return 0;
    if (!readGrid(f, &g->maze)) { fclose(f); return 0; }

    Player *p = &g->player;
    if (fscanf(f, "%d %d %d %d %d", &p->pos.r, &p->pos.c, &p->keys, &p->moves, &n) != 5
        || !inside(&g->maze, p->pos.r, p->pos.c)
        || g->maze.g[p->pos.r][p->pos.c] == WALL
        || p->keys < 0 || p->moves < 0 || n < 1 || n > 1000000) goto fail;

    arr = malloc(n * sizeof(Step));
    if (!arr) goto fail;
    for (int i = 0; i < n; i++)
        if (fscanf(f, "%d %d %c %d", &arr[i].pos.r, &arr[i].pos.c,
                   &arr[i].before, &arr[i].keysBefore) != 4
            || !inside(&g->maze, arr[i].pos.r, arr[i].pos.c)) goto fail;

    for (int i = n - 1; i >= 0; i--)                     /* rebuild the stack */
        if (!stackPush(&g->history, &arr[i])) goto fail;
    free(arr);
    fclose(f);
    return 1;
fail:
    free(arr);
    fclose(f);
    endGame(g);
    return 0;
}

/* =====================  Game loop and menu  ===================== */

#ifndef MAZE_GUI
void play(Game *g) {
    char line[32];
    char msg[80] = "";

    while (1) {
        printf("\033[H\033[J");                       /* clear screen, cursor to top-left */
        show(&g->maze, &g->player);
        printf("\n@ you  # wall  D door  K key  S start  E exit\n");
        printf("Keys: %d | Moves: %d\n", g->player.keys, g->player.moves);
        if (msg[0]) { printf(">> %s\n", msg); msg[0] = '\0'; }
        printf("[Z/Q/S/D] move  [U] undo  [H] hint  [W] save  [X] menu > ");

        if (!fgets(line, sizeof line, stdin)) return;
        char c = toupper((unsigned char)line[0]);

        if (c == 'X') return;
        else if (c == 'U') {
            if (!undoMove(g)) strcpy(msg, "Nothing to undo.");
        }
        else if (c == 'W') {
            strcpy(msg, saveGame(SAVE_FILE, g) ? "Game saved." : "Save failed!");
        }
        else if (c == 'H') {
            Point nx;
            if (hint(&g->maze, g->player.pos, &nx))
                snprintf(msg, sizeof msg, "Hint: go to row %d, col %d", nx.r, nx.c);
            else
                strcpy(msg, "No path.");
        }
        else if (c != '\0' && strchr("ZQSD", c)) {
            int r = movePlayer(g, c);
            if (r == 0)  strcpy(msg, "You can't go there.");
            if (r == -1) strcpy(msg, "Locked door: you need a key.");

            if (g->player.pos.r == g->maze.exit.r &&
                g->player.pos.c == g->maze.exit.c) {
                printf("\033[H\033[J");
                show(&g->maze, &g->player);
                printf("\n*** You escaped in %d moves! ***\n", g->player.moves);
                return;
            }
        }
        else strcpy(msg, "Unknown command.");
    }
}
static int readInt(const char *prompt, int lo, int hi, int def) {
    char line[32], *end;
    printf("%s", prompt);
    if (!fgets(line, sizeof line, stdin) || line[0] == '\n') return def;
    long v = strtol(line, &end, 10);
    if (end == line || v < lo || v > hi) { printf("Invalid, using %d.\n", def); return def; }
    return (int)v;
}

int main(void) {
    srand((unsigned)time(NULL));
    while (1) {
        printf("\n=== LABYRINTH ===\n1. New game\n2. Resume saved game\n3. Quit\n> ");
        int choice = readInt("", 1, 3, 0);
        if (choice == 3) break;

        Game g;
        if (choice == 1) {
            int size  = readInt("Maze size (7-51, default 15): ", MIN_SIZE, MAX_SIZE, 15);
            int doors = readInt("Number of doors (0-5, default 1): ", 0, MAX_DOORS, 1);
            if (!newGame(&g, size, doors)) { printf("Generation failed.\n"); continue; }
        } else if (choice == 2) {
            if (!loadGame(SAVE_FILE, &g)) { printf("No valid save found.\n"); continue; }
        } else { printf("Invalid choice.\n"); continue; }

        play(&g);
        endGame(&g);
    }
    return 0;
}
#endif
