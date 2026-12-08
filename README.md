# MAZE

MAZE est un jeu de labyrinthe écrit en C. Il comprend une interface console et une interface graphique SDL2. Le labyrinthe contient des murs, des portes, des clés, une position de départ et une sortie.

L'interface graphique adapte la grille à la taille de la fenêtre et réorganise ses commandes sur les écrans plus petits.

## Versions précompilées

Les exécutables sont déjà présents dans `build/`:

```sh
./build/maze-gui
./build/maze
```

Sous Windows, utilisez `build/maze-gui.exe` ou `build/maze.exe`. `SDL2.dll` est incluse dans `build/` pour la version graphique Windows. Sous Linux, la bibliothèque SDL2 doit être installée pour utiliser l'interface graphique.

## Linux (Ubuntu/Debian)

1. Installez le compilateur, Make, `pkg-config` et les fichiers de développement SDL2:

   ```sh
   sudo apt update
   sudo apt install -y build-essential pkg-config libsdl2-dev
   ```

2. Compilez depuis le dossier du projet:

   ```sh
   make
   ```

3. Lancez une version:

   ```sh
   ./build/maze-gui
   ./build/maze
   ```

## Windows (MSYS2 UCRT64)

1. Installez [MSYS2](https://www.msys2.org/), puis ouvrez le terminal **UCRT64**.
2. Mettez les paquets à jour:

   ```sh
   pacman -Syu
   ```

   Si MSYS2 demande de rouvrir le terminal, faites-le avant de poursuivre.

3. Installez les outils de compilation, Make, `pkg-config` et SDL2:

   ```sh
   pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-SDL2
   ```

4. Depuis le dossier du projet, compilez les deux versions:

   ```sh
   make
   ```

5. Lancez une version:

   ```sh
   ./build/maze-gui.exe
   ./build/maze.exe
   ```

## Cibles de compilation

```sh
make          # Compile les versions console et graphique
make console  # Compile uniquement la version console
make gui      # Compile uniquement la version graphique SDL2
make clean    # Supprime les exécutables et SDL2.dll copiée
```

## Contrôles

### Console

- `Z` : haut
- `S` : bas
- `Q` : gauche
- `D` : droite
- `U` : annuler
- `H` : indice
- `W` : sauvegarder dans `save.txt`
- `X` : quitter la partie

Au menu, `1` crée une partie, `2` charge une sauvegarde et `3` quitte le programme.

### Interface graphique

- Flèches ou `Z/Q/S/D` : déplacer le joueur
- `U` : annuler
- `H` : afficher un indice
- `W` : sauvegarder
- `R` : charger `save.txt`
- `N` : nouvelle partie
- `Échap` : quitter

La taille du labyrinthe et le nombre de portes peuvent aussi être modifiés avec les boutons `+` et `-`.

## Symboles et règles

- `@` : joueur dans la console
- `#` : mur infranchissable
- `.` : couloir ouvert
- `S` : case de départ
- `E` : sortie
- `K` : clé
- `D` : porte

Une porte n'est traversable que si le joueur possède au moins une clé. Traverser une porte enregistre son ouverture et consomme une clé. Traverser une clé l'ajoute au compteur. Un mur ou une porte verrouillée bloque le déplacement.

## Génération du labyrinthe

Les dimensions demandées sont limitées entre `MIN_SIZE` (7) et `MAX_SIZE` (51). Une dimension paire est ramenée à la valeur impaire précédente. Le réseau utilise ainsi une bordure extérieure et des cases régulièrement espacées:

- la case `(1,1)` est le départ;
- la génération avance de deux cases à la fois;
- la sortie est `(rows - 2, cols - 2)`;
- le mur situé entre deux cases ouvertes est retiré.

Le générateur réalise un parcours en profondeur avec une pile. À partir du départ, il choisit une direction aléatoire menant à une case non visitée, ouvre le mur intermédiaire, puis poursuit jusqu'à une impasse. Il revient ensuite sur ses traces.

Les portes sont placées sur le chemin principal entre le départ et la sortie. Les clés sont ensuite placées dans des zones accessibles après certaines portes afin de guider progressivement le joueur.

## Types de données

### Types C généraux

- `int` : entier signé pour les dimensions, les indices, les compteurs et les retours de fonctions.
- `size_t` : entier non signé représentant une taille mémoire ou un nombre d'éléments.
- `char` : caractère représentant un symbole de grille ou une commande.
- `char **` : tableau dynamique de chaînes; dans `Maze`, chaque élément est une ligne du labyrinthe.
- `unsigned char` : octet utilisé par les piles et files génériques pour copier des éléments sans connaître leur type.
- `FILE *` : flux utilisé pour lire ou écrire `save.txt`.
- `SDL_Rect` : rectangle contenant `x`, `y`, `w` et `h`.
- `SDL_Renderer *` : contexte utilisé pour dessiner avec SDL2.
- `SDL_Window *` : fenêtre principale SDL2.
- `SDL_Event` : événement reçu par SDL2, tel qu'un clic ou une touche.
- `SDL_Keycode` : identifiant numérique d'une touche SDL2.

### Types définis dans `maze.h`

#### `Point`

```c
typedef struct { int r, c; } Point;
```

`r` est le numéro de ligne et `c` le numéro de colonne. Les coordonnées commencent à `0`.

#### `Step`

```c
typedef struct {
    Point pos;
    char before;
    int keysBefore;
} Step;
```

Mémoire nécessaire pour annuler un déplacement:

- `pos` : case atteinte;
- `before` : contenu de la case avant modification;
- `keysBefore` : nombre de clés avant le déplacement.

#### `Maze`

```c
typedef struct {
    char **g;
    int rows, cols;
    Point start, exit;
} Maze;
```

Contient la grille: `g` contient les lignes, `rows` et `cols` donnent ses dimensions, `start` donne le départ et `exit` donne la sortie.

#### `Player`

```c
typedef struct {
    Point pos;
    int keys, moves;
} Player;
```

Décrit le joueur: sa position, son nombre de clés et son nombre de déplacements.

#### `Game`

```c
typedef struct {
    Maze maze;
    Player player;
    Stack history;
} Game;
```

Réunit le labyrinthe, le joueur et la pile d'historique nécessaire à l'annulation.

### Types définis dans `datastruct.h`

#### `Stack`

```c
typedef struct {
    struct SNode *top;
    size_t elemSize;
    int size;
} Stack;
```

Pile générique: `top` pointe vers le sommet, `elemSize` donne la taille d'un élément en octets et `size` compte les éléments. Les éléments sont retirés du sommet en dernier arrivé, premier sorti.

#### `Queue`

```c
typedef struct {
    struct QNode *front, *rear;
    size_t elemSize;
    int size;
} Queue;
```

File générique: `front` pointe vers le premier élément, `rear` vers le dernier, `elemSize` donne la taille d'un élément et `size` compte les éléments. Les éléments sont retirés dans leur ordre d'arrivée.

#### `SNode` et `QNode`

Types internes à `datastruc.c`. Chaque nœud contient un pointeur vers le nœud suivant et un tableau flexible `data[]` contenant une copie de l'élément.

### Types graphiques

#### `Glyph`

Décrit un caractère dessiné en bitmap. `ch` contient le caractère ASCII et `rows[7]` contient sept lignes de 5 bits.

#### `Layout`

Décrit les dimensions calculées pour l'interface graphique: taille d'une case, position de la grille, rectangles des boutons, panneaux latéraux ou inférieurs.

## Constantes

- `MIN_SIZE` : taille minimale, 7.
- `MAX_SIZE` : taille maximale, 51.
- `MAX_DOORS` : nombre maximal de portes, 5.
- `SAVE_FILE` : nom du fichier de sauvegarde, `save.txt`.
- `WALL`, `OPEN`, `START`, `EXIT`, `DOOR`, `KEY` : caractères `#`, `.`, `S`, `E`, `D` et `K`.

## Fonctions du jeu

### Fonctions publiques

#### `freeMaze(Maze *m)`
Libère les lignes de la grille puis le tableau de lignes, puis remet `g` à `NULL`.

#### `generateMaze(Maze *m, int rows, int cols, int nDoors)`
Limite les dimensions, les transforme en valeurs impaires, alloue la grille, creuse le labyrinthe, place la sortie puis les portes et les clés.

#### `newGame(Game *g, int size, int nDoors)`
Initialise une partie, génère son labyrinthe, place le joueur au départ et ajoute cet état initial à l'historique.

#### `endGame(Game *g)`
Vide l'historique des déplacements et libère la mémoire du labyrinthe.

#### `movePlayer(Game *g, char dir)`
Déplace le joueur selon `Z`, `S`, `Q` ou `D`, refuse les murs et les portes verrouillées, collecte les clés, ouvre les portes et conserve l'action dans l'historique. Retourne `1` pour une réussite, `0` pour un blocage et `-1` pour une porte sans clé.

#### `undoMove(Game *g)`
Retire le dernier déplacement, restaure son état précédent, restaure le compteur de clés et repositionne le joueur.

#### `hint(const Maze *m, Point from, Point *next)`
Demande un indice depuis une position avec zéro clé disponible.

#### `hintWithKeys(const Maze *m, Point from, int keys, Point *next)`
Recherche le chemin le plus court jusqu'à la sortie en tenant compte des clés disponibles, des clés encore présentes, des portes ouvertes et des portes verrouillées.

#### `encodeHintState(int pos, int N, int keys, int doorStates, int keyStates, int doorMask, int keyMask)`
Encode dans un seul entier l'état complet utilisé par la recherche d'indice: position, nombre de clés, masque des portes ouvertes et masque des clés collectées. Cet entier sert d'index dans les tableaux de parcours.

#### `saveGame(const char *file, const Game *g)`
Écrit dans un fichier les dimensions, la grille, l'état du joueur et l'historique complet des déplacements.

#### `loadGame(const char *file, Game *g)`
Charge et valide une partie enregistrée. Elle vérifie les dimensions, les symboles, les positions de départ et de sortie, la position du joueur et l'historique.

#### `play(Game *g)`
Exécute la boucle interactive de la version console, affiche la grille et traite les commandes.

#### `main(void)`
Initialise les nombres aléatoires, affiche le menu, crée une partie ou charge une sauvegarde, puis libère les ressources à la fin.

### Fonctions internes de génération

#### `inside(const Maze *m, int r, int c)`
Retourne vrai si `(r,c)` appartient aux dimensions de la grille.

#### `allocGrid(Maze *m, int rows, int cols)`
Alloue le tableau de lignes, remplit chaque ligne de murs et ajoute le caractère nul final.

#### `bfs(const Maze *m, Point from, int blockDoors, Point *par, char *vis)`
Effectue un parcours en largeur depuis `from`. `vis` mémorise les cases découvertes et `par` mémorise leurs parents. Avec `blockDoors`, les portes sont temporairement interdites.

#### `buildPath(const Maze *m, Point to, const Point *par, const char *vis, Point *path)`
Reconstruit un chemin depuis les parents du parcours en largeur et écrit les positions dans l'ordre du départ vers `to`.

#### `carve(Maze *m)`
Creuse le labyrinthe avec une pile, ouvre les cases accessibles et retire les murs intermédiaires.

#### `placeDoorsAndKeys(Maze *m, int wanted)`
Place les portes sur le chemin principal puis les clés dans des zones progressivement accessibles.

#### `readGrid(FILE *f, Maze *m)`
Lit une grille depuis une sauvegarde, vérifie ses dimensions et ses symboles, puis retrouve `S` et `E`.

#### `readInt(const char *prompt, int lo, int hi, int def)`
Lit un entier à partir de la console et impose des bornes. Une entrée invalide utilise `def`.

#### `show(const Maze *m, const Player *p)`
Affiche la grille en mode console. Le caractère `@` remplace temporairement le contenu affiché sous le joueur.

## Fonctions des piles et files

#### `stackInit(Stack *s, size_t elemSize)`
Initialise une pile vide et mémorise la taille d'un élément.

#### `stackPush(Stack *s, const void *elem)`
Alloue un nœud, copie `elem` dans ce nœud et l'ajoute au sommet.

#### `stackPop(Stack *s, void *out)`
Retire le sommet. Si `out` est fourni, copie sa valeur avant libération.

#### `stackPeek(const Stack *s, void *out)`
Copie le sommet sans le retirer.

#### `stackIsEmpty(const Stack *s)`
Retourne vrai si la pile est vide.

#### `stackSize(const Stack *s)`
Retourne le nombre d'éléments de la pile.

#### `stackToArray(const Stack *s, void *out)`
Copie les éléments du sommet vers la base dans une zone fournie par l'appelant.

#### `stackClear(Stack *s)`
Retire tous les éléments jusqu'à vider la pile.

#### `queueInit(Queue *q, size_t elemSize)`
Initialise une file vide avec la taille des éléments.

#### `enqueue(Queue *q, const void *elem)`
Alloue un nœud, copie l'élément et ajoute le nœud à la fin de la file.

#### `dequeue(Queue *q, void *out)`
Retire le premier élément. Si `out` est fourni, copie sa valeur avant libération.

#### `queueIsEmpty(const Queue *q)`
Retourne vrai si la file est vide.

#### `queueClear(Queue *q)`
Retire tous les éléments jusqu'à vider la file.

## Fonctions de l'interface graphique

#### `setColor(SDL_Renderer *renderer, Uint8 r, Uint8 g, Uint8 b)`
Fixe la couleur courante de dessin RGB dans SDL2.

#### `findGlyph(char ch)`
Recherche dans la police bitmap intégrée le motif correspondant à un caractère.

#### `drawText(...)`
Dessine une chaîne caractère par caractère avec la police bitmap.

#### `rectAt(int x, int y, int w, int h)`
Construit un `SDL_Rect` à partir de sa position et de ses dimensions.

#### `windowToRenderer(...)`
Convertit les coordonnées fenêtre en coordonnées de rendu selon la mise à l'échelle actuelle.

#### `contains(const SDL_Rect *rect, int x, int y)`
Retourne vrai si un point appartient à un rectangle.

#### `makeLayout(...)`
Calcule la taille des cases, la position de la grille, les panneaux et les rectangles des boutons selon la fenêtre.

#### `drawButton(...)`
Dessine un bouton avec son état normal, survolé ou primaire.

#### `drawCell(...)`
Choisit une couleur selon le symbole de terrain puis dessine la case.

#### `drawPlayer(...)`
Dessine le joueur sous forme d'un cercle bleu.

#### `drawGame(...)`
Redessine complètement la fenêtre: titre, grille, joueur, compteurs, boutons et messages.

#### `setMessage(...)`
Copie un message dans la zone de texte affichée à l'utilisateur.

#### `startNewGame(...)`
Crée une partie avec les paramètres sélectionnés et remplace l'ancien jeu.

#### `performHint(...)`
Obtient la prochaine case recommandée et met à jour le message d'interface.

#### `performUndo(...)`
Annule un déplacement et remet à jour les indicateurs d'indice et de victoire.

#### `resumeGame(...)`
Charge une partie depuis `save.txt` et restaure son état.

#### `movePlayerInGame(...)`
Transmet une direction au moteur, gère les messages et détecte l'arrivée à la sortie.

#### `activateAt(...)`
Interprète un clic de souris et lance l'action correspondant au contrôle sélectionné.

#### `main(int argc, char **argv)`
Initialise SDL, crée la fenêtre, gère les événements clavier et souris, dessine l'interface et libère les ressources à la fermeture.

## Indices et recherche de chemin

Les indices utilisent une recherche en largeur sur un espace d'états contenant:

- la position du joueur;
- le nombre de clés;
- les portes déjà ouvertes;
- les clés déjà collectées.

Une porte verrouillée nécessite une clé. Ouvrir une porte consomme une clé. Une clé collectée est mémorisée pour éviter de la compter plusieurs fois.

## Sauvegarde

`save.txt` contient:

1. les dimensions du labyrinthe;
2. toutes les lignes de la grille;
3. la position, les clés et les déplacements du joueur;
4. le nombre d'éléments de l'historique;
5. les données de chaque déplacement pour permettre l'annulation.

Le chargement vérifie les dimensions, les symboles autorisés, les positions de départ et de sortie, les compteurs et les cases enregistrées.
