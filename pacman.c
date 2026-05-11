#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <windows.h>
#include <time.h>
#include <math.h>
#include <stdbool.h>

// --- Configuration Constants ---
#define WIDTH 28
#define HEIGHT 31
#define NUM_GHOSTS 4
#define FPS 15
#define FRAME_DELAY (1000 / FPS)

// ANSI Color Codes
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_WHITE   "\x1b[37m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_RESET   "\x1b[0m"

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

// --- Enums & Typedefs ---
typedef enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT, DIR_NONE } Direction;
typedef enum { STATE_SCATTER, STATE_CHASE, STATE_FRIGHTENED, STATE_EATEN } GhostState;
typedef enum { TYPE_BLINKY, TYPE_PINKY, TYPE_INKY, TYPE_CLYDE } GhostType;

// --- Advanced Data Structures ---
typedef struct {
    int score;
    int highScore;
    int level;
    int lives;
    int pelletsRemaining;
    bool isGameOver;
    bool isLevelComplete;
    int globalStateTimer;
    bool isScatterMode;
    int ghostMultiplier;
    
    bool fruitActive;
    int fruitTimer;
    int fruitValue;
    char fruitSymbol;
} GameState;

typedef struct {
    int x, y;
    Direction currentDir;
    Direction nextDir;
    int powerTimer;
} PacMan;

typedef struct {
    int x, y;
    int spawnX, spawnY;
    int targetX, targetY;
    Direction currentDir;
    GhostType type;
    GhostState state;
    int releaseTimer;
    char colorCode[10];
} GhostAI;

typedef struct {
    int x, y;
    int scoreChar;
    int timer;
} FloatingScore;

// --- Globals ---
GameState game;
PacMan player;
GhostAI ghosts[NUM_GHOSTS];
FloatingScore popups[NUM_GHOSTS];
char map[HEIGHT][WIDTH + 1];
char screenBuffer[HEIGHT * WIDTH * 20]; // Large buffer for string building

// Safe string appending macro to prevent terminal crashing / tearing
#define BUFFER_PRINT(...) \
    do { \
        int space = sizeof(screenBuffer) - offset; \
        if (space > 0) { \
            int w = snprintf(screenBuffer + offset, space, __VA_ARGS__); \
            if (w > 0) offset += w; \
        } \
    } while(0)

// Classic Arcade Map (28x31)
const char CLASSIC_MAP[HEIGHT][WIDTH + 1] = {
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#O####.#####.##.#####.####O#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.####.##.########.##.####.#",
    "#.####.##.########.##.####.#",
    "#......##....##....##......#",
    "######.##### ## #####.######",
    "     #.##### ## #####.#     ",
    "     #.##          ##.#     ",
    "     #.## ###--### ##.#     ",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "     #.## ######## ##.#     ",
    "     #.##          ##.#     ",
    "     #.## ######## ##.#     ",
    "######.## ######## ##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#.####.#####.##.#####.####.#",
    "#O..##.......  .......##..O#",
    "###.##.##.########.##.##.###",
    "###.##.##.########.##.##.###",
    "#......##....##....##......#",
    "#.##########.##.##########.#",
    "#.##########.##.##########.#",
    "#..........................#",
    "############################"
};

// --- Function Prototypes ---
void enableANSI();
void showMenu();
void showInstructions();
void initGame();
void initLevel();
void loadHighScore();
void saveHighScore();
void gameLoop();
void handleInput();
void updatePlayer();
void updateGhosts();
void setGhostTargets();
void moveGhost(GhostAI* g);
Direction getShortestPath(GhostAI* g, int validDirs[], int numValidDirs);
double getDistance(int x1, int y1, int x2, int y2);
void checkCollisions();
void handlePellets();
void drawScreen();
void resetEntities();
void playSoundEffect(int type);
void gameOverScreen();
void levelCompleteScreen();

// --- MAIN EXECUTION ---
int main(void) {
    srand((unsigned int)time(NULL));
    enableANSI();
    loadHighScore();

    showMenu();
    initGame();
    gameLoop();

    return 0;
}

// --- SYSTEM & UI FUNCTIONS ---

void enableANSI() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD dwMode = 0;
    if (GetConsoleMode(hOut, &dwMode)) {
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    }
}

void loadHighScore() {
    FILE* file = fopen("highscore.txt", "r");
    if (file) {
        fscanf(file, "%d", &game.highScore);
        fclose(file);
    } else {
        game.highScore = 0;
    }
}

void saveHighScore() {
    if (game.score > game.highScore) {
        game.highScore = game.score;
        FILE* file = fopen("highscore.txt", "w");
        if (file) {
            fprintf(file, "%d", game.highScore);
            fclose(file);
        }
    }
}

void playSoundEffect(int type) {
    // 1 = Waka, 2 = Eat Ghost, 3 = Die, 4 = Power Up
    switch(type) {
        case 1: Beep(400, 50); break;
        case 2: Beep(900, 100); Beep(1100, 150); break;
        case 3: Beep(200, 300); Beep(150, 400); Beep(100, 500); break;
        case 4: Beep(500, 100); Beep(700, 100); Beep(900, 200); break;
    }
}

void showMenu() {
    int choice = 0;
    while (choice != '1') {
        system("cls");
        printf(ANSI_COLOR_YELLOW);
        printf("===========================================\n");
        printf("||                                       ||\n");
        printf("||        P A C - M A N   (C)            ||\n");
        printf("||                                       ||\n");
        printf("===========================================\n");
        printf(ANSI_COLOR_RESET);
        printf("\n");
        printf("         High Score: " ANSI_COLOR_CYAN "%06d" ANSI_COLOR_RESET "\n\n", game.highScore);
        printf("         [1] Start Game\n");
        printf("         [2] Instructions\n");
        printf("         [3] Exit\n\n");
        printf("         Select option: ");

        choice = _getch();
        if (choice == '2') {
            showInstructions();
        } else if (choice == '3') {
            exit(0);
        }
    }
}

void showInstructions() {
    system("cls");
    printf(ANSI_COLOR_CYAN "--- HOW TO PLAY ---\n\n" ANSI_COLOR_RESET);
    printf(" * Use " ANSI_COLOR_YELLOW "ARROW KEYS or WASD" ANSI_COLOR_RESET " to navigate the maze.\n");
    printf(" * Eat all the pellets (.) to advance to the next level.\n");
    printf(" * Avoid the Ghosts:\n");
    printf("     " ANSI_COLOR_RED "Blinky (G)" ANSI_COLOR_RESET " - Chases you directly.\n");
    printf("     " ANSI_COLOR_MAGENTA "Pinky  (G)" ANSI_COLOR_RESET " - Tries to ambush you.\n");
    printf("     " ANSI_COLOR_CYAN "Inky   (G)" ANSI_COLOR_RESET " - Flanks your position.\n");
    printf("     " ANSI_COLOR_YELLOW "Clyde  (G)" ANSI_COLOR_RESET " - Wanders randomly.\n");
    printf(" * Eat a Power Pellet (O) to turn ghosts blue and eat them!\n");
    printf(" * Bonus Fruits spawn below the ghost house at 170 and 70 pellets.\n");
    printf("\nPress any key to return to menu...");
    _getch();
}

// --- INITIALIZATION ---

void initGame() {
    game.score = 0;
    game.level = 1;
    game.lives = 3;
    game.isGameOver = false;
    initLevel();
}

void initLevel() {
    game.isLevelComplete = false;
    game.pelletsRemaining = 0;
    game.globalStateTimer = 0;
    game.isScatterMode = true;
    game.ghostMultiplier = 200;
    
    game.fruitActive = false;
    game.fruitTimer = 0;
    game.fruitValue = (game.level == 1) ? 100 : (game.level == 2) ? 300 : 500;
    game.fruitSymbol = (game.level == 1) ? 'C' : (game.level == 2) ? 'S' : 'A';

    // Load Map & Count Pellets
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            map[y][x] = CLASSIC_MAP[y][x];
            if (map[y][x] == '.' || map[y][x] == 'O') {
                game.pelletsRemaining++;
            }
        }
    }
    resetEntities();
}

void resetEntities() {
    // Init Pac-Man
    player.x = 13;
    player.y = 23;
    player.currentDir = DIR_NONE;
    player.nextDir = DIR_NONE;
    player.powerTimer = 0;

    // Init Ghosts
    GhostType types[4] = {TYPE_BLINKY, TYPE_PINKY, TYPE_INKY, TYPE_CLYDE};
    int spawnsX[4] = {13, 13, 11, 15};
    int spawnsY[4] = {11, 14, 14, 14};
    char* colors[4] = {ANSI_COLOR_RED, ANSI_COLOR_MAGENTA, ANSI_COLOR_CYAN, ANSI_COLOR_YELLOW};
    
    for (int i = 0; i < NUM_GHOSTS; i++) {
        ghosts[i].type = types[i];
        ghosts[i].x = spawnsX[i];
        ghosts[i].y = spawnsY[i];
        ghosts[i].spawnX = spawnsX[i];
        ghosts[i].spawnY = spawnsY[i];
        ghosts[i].state = STATE_SCATTER;
        ghosts[i].currentDir = DIR_UP;
        ghosts[i].releaseTimer = i * (50 / game.level); // Staggered release
        snprintf(ghosts[i].colorCode, sizeof(ghosts[i].colorCode), "%s", colors[i]);
    }

    // Init Popups
    for (int i = 0; i < NUM_GHOSTS; i++) {
        popups[i].timer = 0;
    }

    // Countdown
    system("cls");
    drawScreen();
    printf("\n\n" ANSI_COLOR_YELLOW "          READY!" ANSI_COLOR_RESET "\n");
    Sleep(1500);
}

// --- GAME LOOP & TIME MANAGEMENT ---

void gameLoop() {
    DWORD frameStart, frameTime;

    while (!game.isGameOver) {
        frameStart = GetTickCount();

        handleInput();
        updatePlayer();
        handlePellets();
        
        checkCollisions(); // Pre-update collision
        updateGhosts();
        checkCollisions(); // Post-update collision

        // Timer management
        game.globalStateTimer++;
        if (game.globalStateTimer > (200 / game.level)) {
            game.isScatterMode = !game.isScatterMode;
            game.globalStateTimer = 0;
            // Flip ghost direction on state change
            for(int i=0; i<NUM_GHOSTS; i++) {
                if(ghosts[i].state == STATE_CHASE || ghosts[i].state == STATE_SCATTER) {
                    ghosts[i].state = game.isScatterMode ? STATE_SCATTER : STATE_CHASE;
                }
            }
        }

        if (player.powerTimer > 0) {
            player.powerTimer--;
            if (player.powerTimer == 0) {
                game.ghostMultiplier = 200;
                for(int i=0; i<NUM_GHOSTS; i++) {
                    if(ghosts[i].state == STATE_FRIGHTENED) {
                        ghosts[i].state = game.isScatterMode ? STATE_SCATTER : STATE_CHASE;
                    }
                }
            }
        }

        // Handle Fruit Expiration
        if (game.fruitActive && game.fruitTimer > 0) {
            game.fruitTimer--;
            if (game.fruitTimer <= 0) game.fruitActive = false;
        }

        drawScreen();

        if (game.isLevelComplete) {
            levelCompleteScreen();
            game.level++;
            initLevel();
        }

        // Frame timing
        frameTime = GetTickCount() - frameStart;
        if (frameTime < FRAME_DELAY) {
            Sleep(FRAME_DELAY - frameTime);
        }
    }
    
    saveHighScore();
    gameOverScreen();
}

// --- LOGIC & MOVEMENT ---

void handleInput() {
    if (_kbhit()) {
        int key = _getch();
        
        // Handle extended keys (Arrow Keys) which send 0 or 224 first
        if (key == 0 || key == 224) {
            key = _getch();
            switch(key) {
                case 72: player.nextDir = DIR_UP; break;
                case 80: player.nextDir = DIR_DOWN; break;
                case 75: player.nextDir = DIR_LEFT; break;
                case 77: player.nextDir = DIR_RIGHT; break;
            }
        } else {
            switch(key) {
                case 'w': case 'W': player.nextDir = DIR_UP; break;
                case 's': case 'S': player.nextDir = DIR_DOWN; break;
                case 'a': case 'A': player.nextDir = DIR_LEFT; break;
                case 'd': case 'D': player.nextDir = DIR_RIGHT; break;
                case 'q': case 'Q': game.isGameOver = true; break;
                case 'p': case 'P': 
                    printf("\n\n" ANSI_COLOR_YELLOW "       === PAUSED ===" ANSI_COLOR_RESET "\n");
                    while(!_kbhit()) Sleep(100);
                    _getch(); 
                    break;
            }
        }
    }
}

void updatePlayer() {
    // Calculate deltas for current and next intended directions
    int dx_curr = 0, dy_curr = 0;
    int dx_next = 0, dy_next = 0;

    if (player.currentDir == DIR_UP) dy_curr = -1;
    else if (player.currentDir == DIR_DOWN) dy_curr = 1;
    else if (player.currentDir == DIR_LEFT) dx_curr = -1;
    else if (player.currentDir == DIR_RIGHT) dx_curr = 1;

    if (player.nextDir == DIR_UP) dy_next = -1;
    else if (player.nextDir == DIR_DOWN) dy_next = 1;
    else if (player.nextDir == DIR_LEFT) dx_next = -1;
    else if (player.nextDir == DIR_RIGHT) dx_next = 1;

    // Teleport Tunnels
    if (player.x == 0 && player.currentDir == DIR_LEFT) {
        player.x = gameWidth - 1; return;
    }
    if (player.x == gameWidth - 1 && player.currentDir == DIR_RIGHT) {
        player.x = 0; return;
    }

    // Attempt turn if a valid next direction is buffered
    if (player.nextDir != DIR_NONE) {
        int nx_test = player.x + dx_next;
        int ny_test = player.y + dy_next;
        if (ny_test >= 0 && ny_test < gameHeight && nx_test >= 0 && nx_test < gameWidth) {
            if (map[ny_test][nx_test] != '#' && map[ny_test][nx_test] != '-') {
                player.currentDir = player.nextDir;
                player.x = nx_test;
                player.y = ny_test;
                return;
            }
        }
    }

    // Otherwise continue straight
    if (player.currentDir != DIR_NONE) {
        int nx = player.x + dx_curr;
        int ny = player.y + dy_curr;
        if (ny >= 0 && ny < gameHeight && nx >= 0 && nx < gameWidth) {
            if (map[ny][nx] != '#' && map[ny][nx] != '-') {
                player.x = nx;
                player.y = ny;
            }
        }
    }
}

void handlePellets() {
    char tile = map[player.y][player.x];
    if (tile == '.') {
        map[player.y][player.x] = ' ';
        game.score += 10;
        game.pelletsRemaining--;
        playSoundEffect(1);
    } else if (tile == 'O') {
        map[player.y][player.x] = ' ';
        game.score += 50;
        game.pelletsRemaining--;
        player.powerTimer = 150 - (game.level * 10); // Decreases as levels progress
        if (player.powerTimer < 30) player.powerTimer = 30;
        game.ghostMultiplier = 200;
        playSoundEffect(4);
        
        // Frighten active ghosts
        for (int i = 0; i < NUM_GHOSTS; i++) {
            if (ghosts[i].state != STATE_EATEN && ghosts[i].releaseTimer <= 0) {
                ghosts[i].state = STATE_FRIGHTENED;
                // Reversing direction when scared is classic behavior
                if(ghosts[i].currentDir == DIR_UP) ghosts[i].currentDir = DIR_DOWN;
                else if(ghosts[i].currentDir == DIR_DOWN) ghosts[i].currentDir = DIR_UP;
                else if(ghosts[i].currentDir == DIR_LEFT) ghosts[i].currentDir = DIR_RIGHT;
                else if(ghosts[i].currentDir == DIR_RIGHT) ghosts[i].currentDir = DIR_LEFT;
            }
        }
    }

    // Fruit Collision
    int fruitX = (game.difficulty == DIFF_EASY) ? 10 : 13;
    int fruitY = (game.difficulty == DIFF_EASY) ? 12 : 17;
    if (game.fruitActive && player.x == fruitX && player.y == fruitY) {
        game.score += game.fruitValue;
        game.fruitActive = false;
        playSoundEffect(1);
    }

    // Fruit Spawn Logic
    if (!game.fruitActive && game.fruitTimer <= 0) {
        int firstSpawn = (game.difficulty == DIFF_EASY) ? 80 : 170;
        int secondSpawn = (game.difficulty == DIFF_EASY) ? 40 : 70;
        if (game.pelletsRemaining == firstSpawn || game.pelletsRemaining == secondSpawn) {
            game.fruitActive = true;
            game.fruitTimer = game.currentFPS * 10; // 10 seconds of active time
        }
    }

    if (game.score > game.highScore) {
        game.highScore = game.score;
    }

    if (game.pelletsRemaining <= 0) {
        game.isLevelComplete = true;
    }
}

// --- GHOST AI & PATHFINDING ---

void updateGhosts() {
    setGhostTargets();
    for (int i = 0; i < NUM_GHOSTS; i++) {
        if (ghosts[i].releaseTimer > 0) {
            ghosts[i].releaseTimer--;
            continue;
        }
        moveGhost(&ghosts[i]);
    }
}

void setGhostTargets() {
    for (int i = 0; i < NUM_GHOSTS; i++) {
        GhostAI* g = &ghosts[i];
        
        if (g->state == STATE_EATEN) {
            g->targetX = g->spawnX;
            g->targetY = g->spawnY;
            continue;
        }

        if (g->state == STATE_SCATTER) {
            // Corners for scatter mode
            if (g->type == TYPE_BLINKY) { g->targetX = gameWidth - 2; g->targetY = 1; }
            else if (g->type == TYPE_PINKY) { g->targetX = 1; g->targetY = 1; }
            else if (g->type == TYPE_INKY) { g->targetX = gameWidth - 2; g->targetY = gameHeight - 2; }
            else if (g->type == TYPE_CLYDE) { g->targetX = 1; g->targetY = gameHeight - 2; }
            continue;
        }

        // Chase Mode Behaviors
        if (g->type == TYPE_BLINKY) {
            // Directly target player
            g->targetX = player.x;
            g->targetY = player.y;
        } 
        else if (g->type == TYPE_PINKY) {
            // Ambush (target 4 tiles ahead)
            g->targetX = player.x;
            g->targetY = player.y;
            if (player.currentDir == DIR_UP) g->targetY -= 4;
            else if (player.currentDir == DIR_DOWN) g->targetY += 4;
            else if (player.currentDir == DIR_LEFT) g->targetX -= 4;
            else if (player.currentDir == DIR_RIGHT) g->targetX += 4;
        }
        else if (g->type == TYPE_INKY) {
            // Flank (Using Blinky's pos and Pacman's pos for a pivot)
            g->targetX = player.x + (rand() % 5 - 2); 
            g->targetY = player.y + (rand() % 5 - 2);
        }
        else if (g->type == TYPE_CLYDE) {
            // Wander if far, retreat if close
            double dist = getDistance(g->x, g->y, player.x, player.y);
            if (dist > 8.0) {
                g->targetX = player.x;
                g->targetY = player.y;
            } else {
                g->targetX = 1;
                g->targetY = gameHeight - 2;
            }
        }
    }
}

void moveGhost(GhostAI* g) {
    // Movement speed manipulation
    if (g->state == STATE_FRIGHTENED && (game.globalStateTimer % 2 == 0)) return; // Slower
    if (g->state == STATE_EATEN && (game.globalStateTimer % 2 == 0)) {
        // Faster return to base (moves twice per frame logic handled differently, simplified here)
    }

    int dx_opts[] = {0, 0, -1, 1}; // UP, DOWN, LEFT, RIGHT
    int dy_opts[] = {-1, 1, 0, 0};
    Direction dirs[] = {DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT};
    Direction oppDirs[] = {DIR_DOWN, DIR_UP, DIR_RIGHT, DIR_LEFT}; // Opposites

    int validDirs[4];
    int numValid = 0;

    // Check available directions (Ghosts cannot reverse direction)
    for (int i = 0; i < 4; i++) {
        if (dirs[i] == oppDirs[g->currentDir]) continue; // Prevent reverse

        int nx = g->x + dx_opts[i];
        int ny = g->y + dy_opts[i];

        // Teleport wrap-around
        if (nx < 0) nx = gameWidth - 1;
        if (nx >= gameWidth) nx = 0;

        if (ny >= 0 && ny < gameHeight) {
            char tile = map[ny][nx];
            if (tile != '#') {
                // Ghost house gate constraint
                if (tile == '-' && g->state != STATE_EATEN && g->state != STATE_SCATTER && g->releaseTimer <= 0) {
                    continue; 
                }
                validDirs[numValid++] = dirs[i];
            }
        }
    }

    if (numValid == 0) return; // Trapped

    if (g->state == STATE_FRIGHTENED) {
        g->currentDir = validDirs[rand() % numValid]; // Random turning
    } else {
        g->currentDir = getShortestPath(g, validDirs, numValid); // A* Style Target approach
    }

    // Apply movement
    if (g->currentDir == DIR_UP) g->y--;
    else if (g->currentDir == DIR_DOWN) g->y++;
    else if (g->currentDir == DIR_LEFT) g->x--;
    else if (g->currentDir == DIR_RIGHT) g->x++;

    // Wrap-around bounds fix
    if (g->x < 0) g->x = gameWidth - 1;
    if (g->x >= gameWidth) g->x = 0;

    // Revive if eaten and reached base
    if (g->state == STATE_EATEN && g->x == g->spawnX && g->y == g->spawnY) {
        g->state = STATE_CHASE;
        g->currentDir = DIR_UP;
    }
}

Direction getShortestPath(GhostAI* g, int validDirs[], int numValidDirs) {
    double minDist = 9999.0;
    Direction bestDir = validDirs[0];

    for (int i = 0; i < numValidDirs; i++) {
        int testX = g->x;
        int testY = g->y;

        if (validDirs[i] == DIR_UP) testY--;
        else if (validDirs[i] == DIR_DOWN) testY++;
        else if (validDirs[i] == DIR_LEFT) testX--;
        else if (validDirs[i] == DIR_RIGHT) testX++;

        double dist = getDistance(testX, testY, g->targetX, g->targetY);
        if (dist < minDist) {
            minDist = dist;
            bestDir = validDirs[i];
        }
    }
    return bestDir;
}

double getDistance(int x1, int y1, int x2, int y2) {
    // Using Euclidean distance for targeting precision
    return sqrt(pow((double)(x2 - x1), 2) + pow((double)(y2 - y1), 2));
}

void checkCollisions() {
    for (int i = 0; i < NUM_GHOSTS; i++) {
        if (ghosts[i].x == player.x && ghosts[i].y == player.y) {
            if (ghosts[i].state == STATE_FRIGHTENED) {
                // Set up floating score popup
                popups[i].x = ghosts[i].x;
                popups[i].y = ghosts[i].y;
                popups[i].scoreChar = (game.ghostMultiplier == 200) ? '2' : (game.ghostMultiplier == 400) ? '4' : (game.ghostMultiplier == 800) ? '8' : 'K';
                popups[i].timer = game.currentFPS; // Show for 1 second
                
                game.score += game.ghostMultiplier;
                game.ghostMultiplier *= 2; // Combos!
                ghosts[i].state = STATE_EATEN;
                playSoundEffect(2);
            } else if (ghosts[i].state == STATE_CHASE || ghosts[i].state == STATE_SCATTER) {
                playSoundEffect(3);
                game.lives--;
                if (game.lives <= 0) {
                    game.isGameOver = true;
                } else {
                    resetEntities();
                }
                return; // Early exit prevents multiple deaths in one frame
            }
        }
    }
}

// --- RENDERING ENGINE ---

void drawScreen() {
    int offset = 0;
    
    BUFFER_PRINT("\x1b[H\n");
    
    BUFFER_PRINT(
        ANSI_COLOR_YELLOW "SCORE: %06d" ANSI_COLOR_RESET "   " ANSI_COLOR_CYAN "HIGH SCORE: %06d" ANSI_COLOR_RESET "\n", 
        game.score, game.highScore);
    
    BUFFER_PRINT("LIVES: %d        LEVEL: %d\n", game.lives, game.level);

    if (player.powerTimer > 0) {
        BUFFER_PRINT(ANSI_COLOR_GREEN ">>> POWER MODE: %03d <<<" ANSI_COLOR_RESET "\n", player.powerTimer);
    } else {
        BUFFER_PRINT("\n"); // Padding
    }
    
    // Toggle variables for animations
    bool mouthOpen = (GetTickCount() / 150) % 2 == 0;
    bool flashWhite = (player.powerTimer > 0 && player.powerTimer < 30 && (GetTickCount() / 150) % 2 == 0);

    // Render Grid
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            bool isGhost = false;
            bool isPopup = false;
            
            // Draw Score Popups First
            for (int k = 0; k < NUM_GHOSTS; k++) {
                if (popups[k].timer > 0 && popups[k].x == x && popups[k].y == y) {
                    BUFFER_PRINT(ANSI_COLOR_GREEN "%c" ANSI_COLOR_RESET, popups[k].scoreChar);
                    popups[k].timer--;
                    isPopup = true;
                    break;
                }
            }
            if (isPopup) continue;
            
            // Check for ghosts at tile
            for (int i = 0; i < NUM_GHOSTS; i++) {
                if (ghosts[i].x == x && ghosts[i].y == y) {
                    if (ghosts[i].state == STATE_FRIGHTENED) {
                        if (flashWhite) {
                            BUFFER_PRINT(ANSI_COLOR_WHITE "M" ANSI_COLOR_RESET);
                        } else {
                            BUFFER_PRINT(ANSI_COLOR_BLUE "M" ANSI_COLOR_RESET);
                        }
                    } else if (ghosts[i].state == STATE_EATEN) {
                        BUFFER_PRINT(ANSI_COLOR_WHITE "\"" ANSI_COLOR_RESET); // Eyes returning
                    } else {
                        BUFFER_PRINT("%sG%s", ghosts[i].colorCode, ANSI_COLOR_RESET);
                    }
                    isGhost = true;
                    break;
                }
            }
            if (isGhost) continue;

            // Check for Pacman
            if (player.x == x && player.y == y) {
                char pacChar = 'O'; 
                if (mouthOpen) {
                    if (player.currentDir == DIR_UP) pacChar = 'V';
                    else if (player.currentDir == DIR_DOWN) pacChar = '^';
                    else if (player.currentDir == DIR_LEFT) pacChar = '>';
                    else if (player.currentDir == DIR_RIGHT) pacChar = '<';
                    else pacChar = 'C';
                }
                BUFFER_PRINT(ANSI_COLOR_YELLOW "%c" ANSI_COLOR_RESET, pacChar);
            } else {
                // Draw Map Elements
                char c = map[y][x];
                if (game.fruitActive && x == 13 && y == 17) BUFFER_PRINT(ANSI_COLOR_RED "%c" ANSI_COLOR_RESET, game.fruitSymbol);
                else if (c == '#') BUFFER_PRINT(ANSI_COLOR_BLUE "\xDB" ANSI_COLOR_RESET);
                else if (c == '-') BUFFER_PRINT(ANSI_COLOR_WHITE "=" ANSI_COLOR_RESET);
                else if (c == '.') BUFFER_PRINT(ANSI_COLOR_WHITE "." ANSI_COLOR_RESET);
                else if (c == 'O') BUFFER_PRINT(ANSI_COLOR_YELLOW "O" ANSI_COLOR_RESET);
                else BUFFER_PRINT(" ");
            }
        }
        BUFFER_PRINT("\n");
    }
    
    BUFFER_PRINT("\n[W/A/S/D or ARROWS] Move | [P] Pause | [Q] Quit\n");
    
    // Print everything at once to prevent flicker
    fputs(screenBuffer, stdout);
}

// --- ENDGAME & SCREENS ---

void levelCompleteScreen() {
    system("cls");
    printf(ANSI_COLOR_GREEN);
    printf("\n\n\n");
    printf("        ======================\n");
    printf("           LEVEL %d CLEARED!  \n", game.level);
    printf("        ======================\n");
    printf(ANSI_COLOR_RESET);
    printf("\n           Score: %06d\n", game.score);
    Sleep(2500);
}

void gameOverScreen() {
    system("cls");
    printf(ANSI_COLOR_RED);
    printf("\n\n\n");
    printf("        ======================\n");
    printf("             GAME OVER!       \n");
    printf("        ======================\n");
    printf(ANSI_COLOR_RESET);
    printf("\n           Final Score: %06d\n", game.score);
    printf("           Level Reached: %d\n\n", game.level);
    
    if (game.score >= game.highScore) {
        printf(ANSI_COLOR_YELLOW "        NEW HIGH SCORE!!\n" ANSI_COLOR_RESET);
    }

    printf("\n        Press any key to exit...\n");
    _getch();
}
