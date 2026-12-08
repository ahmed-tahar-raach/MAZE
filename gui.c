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
    int sidePanel;
    int movesY, keysY, sizeY, doorsY;
    int sizeLabelX, doorsLabelX, sizeValueX, doorsValueX;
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

static void windowToRenderer(SDL_Window *window, SDL_Renderer *renderer,
                             int *x, int *y) {
    int windowWidth, windowHeight, outputWidth, outputHeight;
    SDL_GetWindowSize(window, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0
        || SDL_GetRendererOutputSize(renderer, &outputWidth, &outputHeight) != 0)
        return;
    *x = *x * outputWidth / windowWidth;
    *y = *y * outputHeight / windowHeight;
}

static int contains(const SDL_Rect *rect, int x, int y) {
    return x >= rect->x && x < rect->x + rect->w
        && y >= rect->y && y < rect->y + rect->h;
}

static Layout makeLayout(const Game *game, int width, int height) {
    const int margin = 20;
    const int headerHeight = 82;
    const int panelWidth = 220;
    Layout layout = {0};
    int availableWidth, availableHeight, cellWidth, cellHeight;

    layout.sidePanel = width >= 820 && height >= 520;
    layout.panelX = layout.sidePanel ? width - margin - panelWidth : margin;
    availableWidth = layout.sidePanel
        ? layout.panelX - margin * 2
        : width - margin * 2;
    availableHeight = layout.sidePanel
        ? height - headerHeight - margin
        : height - headerHeight - 154;
    if (availableWidth < 1) availableWidth = 1;
    if (availableHeight < 1) availableHeight = 1;

    cellWidth = availableWidth / game->maze.cols;
    cellHeight = availableHeight / game->maze.rows;
    layout.cell = cellWidth < cellHeight ? cellWidth : cellHeight;
    if (layout.cell < 1) layout.cell = 1;
    if (layout.cell > 24) layout.cell = 24;

    layout.gridX = margin + (availableWidth - game->maze.cols * layout.cell) / 2;
    layout.gridY = headerHeight
        + (availableHeight - game->maze.rows * layout.cell) / 2;

    if (layout.sidePanel) {
        int buttonWidth = (panelWidth - 8) / 2;
        int buttonHeight = 36;
        int buttonGap = 8;
        int buttonY = 292;
        layout.movesY = 120;
        layout.keysY = 148;
        layout.sizeY = 202;
        layout.doorsY = 244;
        layout.sizeLabelX = layout.panelX;
        layout.doorsLabelX = layout.panelX;
        layout.sizeDown = rectAt(layout.panelX + 66, layout.sizeY - 6, 30, 28);
        layout.sizeValueX = layout.panelX + 112;
        layout.sizeUp = rectAt(layout.panelX + 174, layout.sizeY - 6, 30, 28);
        layout.doorsDown = rectAt(layout.panelX + 66, layout.doorsY - 6, 30, 28);
        layout.doorsValueX = layout.panelX + 112;
        layout.doorsUp = rectAt(layout.panelX + 174, layout.doorsY - 6, 30, 28);
        layout.newGame = rectAt(layout.panelX, buttonY,
                                buttonWidth, buttonHeight);
        layout.undo = rectAt(layout.panelX + buttonWidth + buttonGap, buttonY,
                             buttonWidth, buttonHeight);
        layout.showHint = rectAt(layout.panelX, buttonY + buttonHeight + buttonGap,
                                 buttonWidth, buttonHeight);
        layout.save = rectAt(layout.panelX + buttonWidth + buttonGap,
                             buttonY + buttonHeight + buttonGap,
                             buttonWidth, buttonHeight);
        layout.resume = rectAt(layout.panelX,
                               buttonY + 2 * (buttonHeight + buttonGap),
                               buttonWidth, buttonHeight);
        layout.quit = rectAt(layout.panelX + buttonWidth + buttonGap,
                             buttonY + 2 * (buttonHeight + buttonGap),
                             buttonWidth, buttonHeight);
    } else {
        int groupWidth = (width - margin * 3) / 2;
        int buttonWidth = (width - margin * 2 - 16) / 3;
        int buttonHeight = 32;
        int firstButtonY = height - 88;
        int secondButtonY = height - 48;
        int sizeGroupX = margin;
        int doorsGroupX = margin * 2 + groupWidth;
        layout.movesY = 64;
        layout.keysY = 64;
        layout.sizeY = height - 132;
        layout.doorsY = layout.sizeY;
        layout.sizeLabelX = sizeGroupX;
        layout.doorsLabelX = doorsGroupX;
        layout.sizeDown = rectAt(sizeGroupX + 64, layout.sizeY - 6, 28, 28);
        layout.sizeValueX = sizeGroupX + 101;
        layout.sizeUp = rectAt(sizeGroupX + 140, layout.sizeY - 6, 28, 28);
        layout.doorsDown = rectAt(doorsGroupX + 68, layout.doorsY - 6, 28, 28);
        layout.doorsValueX = doorsGroupX + 105;
        layout.doorsUp = rectAt(doorsGroupX + 144, layout.doorsY - 6, 28, 28);
        layout.newGame = rectAt(margin, firstButtonY, buttonWidth, buttonHeight);
        layout.undo = rectAt(margin + buttonWidth + 8, firstButtonY,
                             buttonWidth, buttonHeight);
        layout.showHint = rectAt(margin + 2 * (buttonWidth + 8), firstButtonY,
                                 buttonWidth, buttonHeight);
        layout.save = rectAt(margin, secondButtonY, buttonWidth, buttonHeight);
        layout.resume = rectAt(margin + buttonWidth + 8, secondButtonY,
                               buttonWidth, buttonHeight);
        layout.quit = rectAt(margin + 2 * (buttonWidth + 8), secondButtonY,
                             buttonWidth, buttonHeight);
    }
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
    int scale = 2;
    int textWidth = ((int)strlen(label) * 6 - 1) * scale;
    if (textWidth > rect->w - 8 || 14 > rect->h - 6) {
        scale = 1;
        textWidth = (int)strlen(label) * 6 - 1;
    }
    drawText(renderer, rect->x + (rect->w - textWidth) / 2,
             rect->y + (rect->h - 7 * scale) / 2,
             label, scale, 248, 250, 252);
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

static void drawGame(SDL_Window *window, SDL_Renderer *renderer,
                    const Game *game, int size,
                    int doors, const char *message, Point hintCell) {
    int width, height, mouseX, mouseY;
    SDL_GetRendererOutputSize(renderer, &width, &height);
    if (width <= 0 || height <= 0) return;
    SDL_GetMouseState(&mouseX, &mouseY);
    windowToRenderer(window, renderer, &mouseX, &mouseY);
    Layout layout = makeLayout(game, width, height);

    setColor(renderer, 15, 23, 42);
    SDL_RenderClear(renderer);
    drawText(renderer, 20, 14, "MAZE", 3, 248, 250, 252);
    drawText(renderer, 92, 20, "GUIDE", 2, 148, 163, 184);
    drawText(renderer, 20, 48, message, 1, 148, 210, 170);

    for (int r = 0; r < game->maze.rows; r++)
        for (int c = 0; c < game->maze.cols; c++) {
            int gap = layout.cell >= 6 ? 1 : 0;
            SDL_Rect cell = {
                layout.gridX + c * layout.cell,
                layout.gridY + r * layout.cell,
                layout.cell - gap,
                layout.cell - gap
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

    int playerRadius = (layout.cell - 1) / 2;
    if (playerRadius > layout.cell / 3) playerRadius = layout.cell / 3;
    drawPlayer(renderer,
               layout.gridX + game->player.pos.c * layout.cell + layout.cell / 2,
               layout.gridY + game->player.pos.r * layout.cell + layout.cell / 2,
               playerRadius);

    char value[32];
    if (layout.sidePanel) {
        drawText(renderer, layout.panelX, 92, "STATUS", 2, 148, 163, 184);
        snprintf(value, sizeof value, "MOVES: %d", game->player.moves);
        drawText(renderer, layout.panelX, layout.movesY, value, 1, 248, 250, 252);
        snprintf(value, sizeof value, "KEYS: %d", game->player.keys);
        drawText(renderer, layout.panelX, layout.keysY, value, 1, 248, 250, 252);
    } else {
        snprintf(value, sizeof value, "MOVES: %d", game->player.moves);
        drawText(renderer, 20, layout.movesY, value, 1, 248, 250, 252);
        snprintf(value, sizeof value, "KEYS: %d", game->player.keys);
        drawText(renderer, width / 2, layout.keysY, value, 1, 248, 250, 252);
    }

    drawText(renderer, layout.sizeLabelX,
             layout.sizeY, "SIZE", layout.sidePanel ? 2 : 1, 203, 213, 225);
    drawButton(renderer, &layout.sizeDown, "-", mouseX, mouseY, 0);
    snprintf(value, sizeof value, "%d", size);
    drawText(renderer, layout.sizeValueX, layout.sizeY, value, 2, 248, 250, 252);
    drawButton(renderer, &layout.sizeUp, "+", mouseX, mouseY, 0);
    drawText(renderer, layout.doorsLabelX,
             layout.doorsY, "DOORS", layout.sidePanel ? 2 : 1,
             203, 213, 225);
    drawButton(renderer, &layout.doorsDown, "-", mouseX, mouseY, 0);
    snprintf(value, sizeof value, "%d", doors);
    drawText(renderer, layout.doorsValueX, layout.doorsY, value, 2,
             248, 250, 252);
    drawButton(renderer, &layout.doorsUp, "+", mouseX, mouseY, 0);

    drawButton(renderer, &layout.newGame, "NEW GAME", mouseX, mouseY, 1);
    drawButton(renderer, &layout.undo, "UNDO", mouseX, mouseY, 0);
    drawButton(renderer, &layout.showHint, "HINT", mouseX, mouseY, 0);
    drawButton(renderer, &layout.save, "SAVE", mouseX, mouseY, 0);
    drawButton(renderer, &layout.resume, "RESUME", mouseX, mouseY, 0);
    drawButton(renderer, &layout.quit, "QUIT", mouseX, mouseY, 0);

    if (layout.sidePanel) {
        drawText(renderer, layout.panelX, height - 62, "ARROWS OR ZQSD", 1,
                 148, 163, 184);
        drawText(renderer, layout.panelX, height - 46, "U UNDO H HINT", 1,
                 148, 163, 184);
        drawText(renderer, layout.panelX, height - 30, "W SAVE R LOAD N NEW", 1,
                 148, 163, 184);
    }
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
    if (hintWithKeys(&game->maze, game->player.pos, game->player.keys, hintCell))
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
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1180, 800,
        SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 480, 360);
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
                int x = event.button.x, y = event.button.y;
                windowToRenderer(window, renderer, &x, &y);
                Layout layout = makeLayout(&game, width, height);
                activateAt(&game, &valid, &size, &doors, &won, &hintCell,
                           message, sizeof message, &layout,
                           x, y, &running);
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
        drawGame(window, renderer, &game, size, doors, message, hintCell);
    }

    if (valid) endGame(&game);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
