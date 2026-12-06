#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "maze.h"

typedef struct {
    char ch;
    unsigned char rows[7];
} Glyph;

typedef struct {
    int cell;
    int gridX, gridY, panelX;
    SDL_Rect sizeDown, sizeUp, doorsDown, doorsUp;
    SDL_Rect newGame, undo, showHint, save, resume, quit;
} Layout;

static const Glyph FONT[] = {
    {'A', {14,17,17,31,17,17,17}}, {'B', {30,17,17,30,17,17,30}},
    {'C', {14,17,16,16,16,17,14}}, {'D', {30,17,17,17,17,17,30}},
    {'E', {31,16,16,30,16,16,31}}, {'F', {31,16,16,30,16,16,16}},
    {'G', {14,17,16,23,17,17,15}}, {'H', {17,17,17,31,17,17,17}},
    {'I', {14,4,4,4,4,4,14}}, {'J', {7,2,2,2,18,18,12}},
    {'K', {17,18,20,24,20,18,17}}, {'L', {16,16,16,16,16,16,31}},
    {'M', {17,27,21,21,17,17,17}}, {'N', {17,25,21,19,17,17,17}},
    {'O', {14,17,17,17,17,17,14}}, {'P', {30,17,17,30,16,16,16}},
    {'Q', {14,17,17,17,21,18,13}}, {'R', {30,17,17,30,20,18,17}},
    {'S', {15,16,16,14,1,1,30}}, {'T', {31,4,4,4,4,4,4}},
    {'U', {17,17,17,17,17,17,14}}, {'V', {17,17,17,17,17,10,4}},
    {'W', {17,17,17,21,21,21,10}}, {'X', {17,17,10,4,10,17,17}},
    {'Y', {17,17,10,4,4,4,4}}, {'Z', {31,1,2,4,8,16,31}},
    {'0', {14,17,19,21,25,17,14}}, {'1', {4,12,4,4,4,4,14}},
    {'2', {14,17,1,2,4,8,31}}, {'3', {30,1,1,14,1,1,30}},
    {'4', {2,6,10,18,31,2,2}}, {'5', {31,16,16,30,1,1,30}},
    {'6', {14,16,16,30,17,17,14}}, {'7', {31,1,2,4,8,8,8}},
    {'8', {14,17,17,14,17,17,14}}, {'9', {14,17,17,15,1,1,14}},
    {':', {0,4,4,0,4,4,0}}, {'-', {0,0,0,31,0,0,0}},
    {'+', {0,4,4,31,4,4,0}}, {'!', {4,4,4,4,4,0,4}}
};

static void setColor(SDL_Renderer *renderer, Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
}

static const Glyph *findGlyph(char ch) {
    for (size_t i = 0; i < sizeof FONT / sizeof FONT[0]; i++)
        if (FONT[i].ch == ch) return &FONT[i];
    return NULL;
}

static void drawText(SDL_Renderer *renderer, int x, int y, const char *text,
                     int scale, Uint8 r, Uint8 g, Uint8 b) {
    setColor(renderer, r, g, b);
    for (; *text; text++, x += 6 * scale) {
        const Glyph *glyph = findGlyph(*text);
        if (!glyph) continue;
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (glyph->rows[row] & (1u << (4 - col))) {
                    SDL_Rect pixel = {x + col * scale, y + row * scale,
                                      scale, scale};
                    SDL_RenderFillRect(renderer, &pixel);
                }
    }
}

static SDL_Rect rectAt(int x, int y, int w, int h) {
    SDL_Rect rect = {x, y, w, h};
    return rect;
}

static int contains(const SDL_Rect *rect, int x, int y) {
    return x >= rect->x && x < rect->x + rect->w
        && y >= rect->y && y < rect->y + rect->h;
}

static Layout makeLayout(const Game *game, int width, int height) {
    Layout layout;
    int availableWidth = width - 48 - 220 - 30;
    int availableHeight = height - 144;
    int cellWidth = availableWidth / game->maze.cols;
    int cellHeight = availableHeight / game->maze.rows;
    layout.cell = cellWidth < cellHeight ? cellWidth : cellHeight;
    if (layout.cell < 4) layout.cell = 4;
    layout.gridX = 24;
    layout.gridY = 120;
    layout.panelX = layout.gridX + game->maze.cols * layout.cell + 30;
    layout.sizeDown = rectAt(layout.panelX + 72, 254, 32, 30);
    layout.sizeUp = rectAt(layout.panelX + 158, 254, 32, 30);
    layout.doorsDown = rectAt(layout.panelX + 72, 298, 32, 30);
    layout.doorsUp = rectAt(layout.panelX + 158, 298, 32, 30);
    layout.newGame = rectAt(layout.panelX, 354, 196, 42);
    layout.undo = rectAt(layout.panelX, 406, 196, 42);
    layout.showHint = rectAt(layout.panelX, 458, 196, 42);
    layout.save = rectAt(layout.panelX, 510, 196, 42);
    layout.resume = rectAt(layout.panelX, 562, 196, 42);
    layout.quit = rectAt(layout.panelX, 614, 196, 42);
    return layout;
}

static void drawButton(SDL_Renderer *renderer, const SDL_Rect *rect,
                       const char *label, int mouseX, int mouseY,
                       int primary) {
    if (primary)
        setColor(renderer, 37, 99, 235);
    else if (contains(rect, mouseX, mouseY))
        setColor(renderer, 71, 85, 105);
    else
        setColor(renderer, 51, 65, 85);
    SDL_RenderFillRect(renderer, rect);
    setColor(renderer, 100, 116, 139);
    SDL_RenderDrawRect(renderer, rect);
    int textWidth = (int)strlen(label) * 12 - 2;
    drawText(renderer, rect->x + (rect->w - textWidth) / 2,
             rect->y + (rect->h - 14) / 2, label, 2, 248, 250, 252);
}

static void drawCell(SDL_Renderer *renderer, char ch, SDL_Rect rect) {
    switch (ch) {
        case WALL:  setColor(renderer, 30, 41, 59); break;
        case DOOR:  setColor(renderer, 220, 74, 74); break;
        case KEY:   setColor(renderer, 245, 180, 55); break;
        case START: setColor(renderer, 52, 150, 110); break;
        case EXIT:  setColor(renderer, 60, 170, 200); break;
        default:    setColor(renderer, 225, 232, 240); break;
    }
    SDL_RenderFillRect(renderer, &rect);
}

static void drawPlayer(SDL_Renderer *renderer, int cx, int cy, int radius) {
    setColor(renderer, 37, 99, 235);
    for (int y = -radius; y <= radius; y++)
        for (int x = -radius; x <= radius; x++)
            if (x * x + y * y <= radius * radius)
                SDL_RenderDrawPoint(renderer, cx + x, cy + y);
}

static void drawGame(SDL_Renderer *renderer, const Game *game, int size,
                    int doors, const char *message, Point hintCell) {
    int width, height, mouseX, mouseY;
    SDL_GetRendererOutputSize(renderer, &width, &height);
    SDL_GetMouseState(&mouseX, &mouseY);
    Layout layout = makeLayout(game, width, height);

    setColor(renderer, 15, 23, 42);
    SDL_RenderClear(renderer);
    drawText(renderer, 26, 28, "MAZE", 4, 248, 250, 252);
    drawText(renderer, 160, 34, "GUIDE", 2, 148, 163, 184);
    drawText(renderer, 26, 82, message, 2, 148, 210, 170);

    for (int r = 0; r < game->maze.rows; r++)
        for (int c = 0; c < game->maze.cols; c++) {
            SDL_Rect cell = {
                layout.gridX + c * layout.cell,
                layout.gridY + r * layout.cell,
                layout.cell - 1,
                layout.cell - 1
            };
            drawCell(renderer, game->maze.g[r][c], cell);
            if (r == hintCell.r && c == hintCell.c) {
                setColor(renderer, 250, 204, 21);
                SDL_RenderDrawRect(renderer, &cell);
                if (cell.w > 3 && cell.h > 3) {
                    SDL_Rect inner = {cell.x + 1, cell.y + 1,
                                      cell.w - 2, cell.h - 2};
                    SDL_RenderDrawRect(renderer, &inner);
                }
            }
        }

    drawPlayer(renderer,
               layout.gridX + game->player.pos.c * layout.cell + layout.cell / 2,
               layout.gridY + game->player.pos.r * layout.cell + layout.cell / 2,
               layout.cell / 3 > 1 ? layout.cell / 3 : 1);

    drawText(renderer, layout.panelX, 132, "STATUS", 2, 148, 163, 184);
    char value[32];
    snprintf(value, sizeof value, "MOVES: %d", game->player.moves);
    drawText(renderer, layout.panelX, 168, value, 2, 248, 250, 252);
    snprintf(value, sizeof value, "KEYS: %d", game->player.keys);
    drawText(renderer, layout.panelX, 202, value, 2, 248, 250, 252);

    drawText(renderer, layout.panelX, 262, "SIZE", 2, 203, 213, 225);
    drawButton(renderer, &layout.sizeDown, "-", mouseX, mouseY, 0);
    snprintf(value, sizeof value, "%d", size);
    drawText(renderer, layout.panelX + 120, 262, value, 2, 248, 250, 252);
    drawButton(renderer, &layout.sizeUp, "+", mouseX, mouseY, 0);
    drawText(renderer, layout.panelX, 306, "DOORS", 2, 203, 213, 225);
    drawButton(renderer, &layout.doorsDown, "-", mouseX, mouseY, 0);
    snprintf(value, sizeof value, "%d", doors);
    drawText(renderer, layout.panelX + 120, 306, value, 2, 248, 250, 252);
    drawButton(renderer, &layout.doorsUp, "+", mouseX, mouseY, 0);

    drawButton(renderer, &layout.newGame, "NEW GAME", mouseX, mouseY, 1);
    drawButton(renderer, &layout.undo, "UNDO", mouseX, mouseY, 0);
    drawButton(renderer, &layout.showHint, "HINT", mouseX, mouseY, 0);
    drawButton(renderer, &layout.save, "SAVE", mouseX, mouseY, 0);
    drawButton(renderer, &layout.resume, "RESUME", mouseX, mouseY, 0);
    drawButton(renderer, &layout.quit, "QUIT", mouseX, mouseY, 0);

    drawText(renderer, layout.panelX, 678, "ARROWS OR ZQSD", 1,
             148, 163, 184);
    drawText(renderer, layout.panelX, 694, "U UNDO  H HINT", 1,
             148, 163, 184);
    drawText(renderer, layout.panelX, 710, "W SAVE R LOAD", 1,
             148, 163, 184);
    drawText(renderer, layout.panelX, 726, "N NEW", 1,
             148, 163, 184);
    SDL_RenderPresent(renderer);
}

static void setMessage(char *message, size_t capacity, const char *text) {
    snprintf(message, capacity, "%s", text);
}

static void startNewGame(Game *game, int *valid, int size, int doors,
                         char *message, size_t capacity) {
    Game next;
    if (!newGame(&next, size, doors)) {
        endGame(&next);
        setMessage(message, capacity, "GENERATION FAILED!");
        return;
    }
    if (*valid) endGame(game);
    *game = next;
    *valid = 1;
    setMessage(message, capacity, "FIND THE EXIT!");
}

static void performHint(const Game *game, Point *hintCell,
                        char *message, size_t capacity) {
    if (hint(&game->maze, game->player.pos, hintCell))
        setMessage(message, capacity, "FOLLOW THE GOLD TILE!");
    else
        setMessage(message, capacity, "NO PATH FOUND!");
}

static void performUndo(Game *game, int *won, Point *hintCell,
                        char *message, size_t capacity) {
    if (undoMove(game)) {
        *won = 0;
        hintCell->r = -1;
        hintCell->c = -1;
        setMessage(message, capacity, "MOVE UNDONE.");
    } else {
        setMessage(message, capacity, "NOTHING TO UNDO.");
    }
}

static void resumeGame(Game *game, int *valid, int *won, Point *hintCell,
                       char *message, size_t capacity) {
    Game loaded;
    if (!loadGame(SAVE_FILE, &loaded)) {
        setMessage(message, capacity, "NO VALID SAVE FOUND.");
        return;
    }
    if (*valid) endGame(game);
    *game = loaded;
    *valid = 1;
    *won = game->player.pos.r == game->maze.exit.r
        && game->player.pos.c == game->maze.exit.c;
    hintCell->r = -1;
    hintCell->c = -1;
    setMessage(message, capacity, "GAME RESUMED.");
}

static void movePlayerInGame(Game *game, char direction, int *won,
                             Point *hintCell, char *message, size_t capacity) {
    if (*won) return;
    int result = movePlayer(game, direction);
    hintCell->r = -1;
    hintCell->c = -1;
    if (result == -1) {
        setMessage(message, capacity, "LOCKED DOOR: FIND A KEY.");
    } else if (result == 0) {
        setMessage(message, capacity, "BLOCKED.");
    } else if (game->player.pos.r == game->maze.exit.r
            && game->player.pos.c == game->maze.exit.c) {
        *won = 1;
        setMessage(message, capacity, "YOU ESCAPED! PRESS N.");
    } else {
        setMessage(message, capacity, "");
    }
}

static void activateAt(Game *game, int *valid, int *size, int *doors,
                       int *won, Point *hintCell, char *message,
                       size_t capacity, const Layout *layout,
                       int x, int y, int *running) {
    if (contains(&layout->sizeDown, x, y) && *size > MIN_SIZE)
        *size -= 2;
    else if (contains(&layout->sizeUp, x, y) && *size < MAX_SIZE)
        *size += 2;
    else if (contains(&layout->doorsDown, x, y) && *doors > 0)
        (*doors)--;
    else if (contains(&layout->doorsUp, x, y) && *doors < MAX_DOORS)
        (*doors)++;
    else if (contains(&layout->newGame, x, y))
        startNewGame(game, valid, *size, *doors, message, capacity);
    else if (contains(&layout->undo, x, y))
        performUndo(game, won, hintCell, message, capacity);
    else if (contains(&layout->showHint, x, y))
        performHint(game, hintCell, message, capacity);
    else if (contains(&layout->save, x, y))
        setMessage(message, capacity,
                   saveGame(SAVE_FILE, game) ? "GAME SAVED." : "SAVE FAILED!");
    else if (contains(&layout->resume, x, y))
        resumeGame(game, valid, won, hintCell, message, capacity);
    else if (contains(&layout->quit, x, y))
        *running = 0;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("MAZE - Labyrinth",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1180, 1000,
        SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 900, 700);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Game game;
    int valid = 0, running = 1, won = 0;
    int size = 15, doors = 1;
    Point hintCell = {-1, -1};
    char message[64] = "";
    startNewGame(&game, &valid, size, doors, message, sizeof message);
    if (!valid) {
        fprintf(stderr, "%s\n", message);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            } else if (event.type == SDL_MOUSEBUTTONDOWN
                    && event.button.button == SDL_BUTTON_LEFT) {
                int width, height;
                SDL_GetRendererOutputSize(renderer, &width, &height);
                Layout layout = makeLayout(&game, width, height);
                activateAt(&game, &valid, &size, &doors, &won, &hintCell,
                           message, sizeof message, &layout,
                           event.button.x, event.button.y, &running);
            } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                SDL_Keycode key = event.key.keysym.sym;
                if (key == SDLK_ESCAPE) running = 0;
                else if (key == SDLK_n)
                    startNewGame(&game, &valid, size, doors, message, sizeof message);
                else if (key == SDLK_u)
                    performUndo(&game, &won, &hintCell, message, sizeof message);
                else if (key == SDLK_h)
                    performHint(&game, &hintCell, message, sizeof message);
                else if (key == SDLK_w)
                    setMessage(message, sizeof message,
                        saveGame(SAVE_FILE, &game) ? "GAME SAVED." : "SAVE FAILED!");
                else if (key == SDLK_r)
                    resumeGame(&game, &valid, &won, &hintCell,
                               message, sizeof message);
                else {
                    char direction = '\0';
                    if (key == SDLK_UP || key == SDLK_z) direction = 'Z';
                    else if (key == SDLK_DOWN || key == SDLK_s) direction = 'S';
                    else if (key == SDLK_LEFT || key == SDLK_q) direction = 'Q';
                    else if (key == SDLK_RIGHT || key == SDLK_d) direction = 'D';
                    if (direction)
                        movePlayerInGame(&game, direction, &won, &hintCell,
                                         message, sizeof message);
                }
            }
        }
        drawGame(renderer, &game, size, doors, message, hintCell);
    }

    if (valid) endGame(&game);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
