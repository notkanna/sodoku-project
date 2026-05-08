#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <string.h>

#define SIZE 9

// ANSI Color Codes for Terminal GUI Effects
#define COLOR_RESET   "\033[0m"
#define COLOR_CYAN    "\033[1;36m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_RED     "\033[1;31m"
#define COLOR_YELLOW  "\033[1;33m"
#define COLOR_MAGENTA "\033[1;35m"

// Function Declarations
void printGrid(int grid[SIZE][SIZE]);
bool isSafe(int grid[SIZE][SIZE], int row, int col, int num);
bool findEmptyLocation(int grid[SIZE][SIZE], int *row, int *col);
bool solveSudoku(int grid[SIZE][SIZE]);
bool isValidSudoku(int grid[SIZE][SIZE]);
void copyGrid(int src[SIZE][SIZE], int dest[SIZE][SIZE]);
void generatePuzzle(int grid[SIZE][SIZE], int difficulty);
void fillDiagonal(int grid[SIZE][SIZE]);
void fillBox(int grid[SIZE][SIZE], int rowStart, int colStart);
int randomGenerator(int num);
void removeDigits(int grid[SIZE][SIZE], int count);
void interactivePlay(int grid[SIZE][SIZE]);
void inputCustomPuzzle(int grid[SIZE][SIZE]);
void clearInputBuffer();
void clearScreen();
void loadingAnimation(const char* text);

int main() {
    // Seed the random generator
    srand((unsigned int)time(NULL));
    char playerName[50];
    
    clearScreen();
    printf(COLOR_MAGENTA "=========================================\n" COLOR_RESET);
    printf(COLOR_CYAN    "    ⚡ NEON SUDOKU TERMINAL EDITION ⚡    \n" COLOR_RESET);
    printf(COLOR_MAGENTA "=========================================\n" COLOR_RESET);
    printf(COLOR_YELLOW  "Enter Player Name: " COLOR_RESET);
    if (fgets(playerName, sizeof(playerName), stdin) != NULL) {
        playerName[strcspn(playerName, "\n")] = 0; // Remove trailing newline
    } else {
        strcpy(playerName, "Player");
    }
    
    int choice;
    do {
        printf("\n" COLOR_GREEN "Welcome, %s! " COLOR_RESET "Please select an option:\n", playerName);
        printf("1. Generate New Puzzle\n");
        printf("2. Input Custom Puzzle\n");
        printf(COLOR_RED "3. Exit\n" COLOR_RESET);
        printf(COLOR_YELLOW "Choice: " COLOR_RESET);
        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf(COLOR_RED "Invalid input. Please enter a number.\n" COLOR_RESET);
            choice = 0;
            continue;
        }
        
        if (choice == 1) {
            int level;
            clearScreen();
            printf(COLOR_CYAN "\n--- Select Difficulty Level ---\n" COLOR_RESET);
            printf(COLOR_GREEN "1. Easy (More clues, single candidate)\n" COLOR_RESET);
            printf(COLOR_YELLOW "2. Medium (Moderate blanks, elimination logic)\n" COLOR_RESET);
            printf(COLOR_RED "3. Hard (Fewer clues, deeper recursion)\n" COLOR_RESET);
            printf("Level: ");
            if (scanf("%d", &level) != 1) {
                clearInputBuffer();
                level = 2;
                printf(COLOR_RED "Invalid input. Defaulting to Medium (2).\n" COLOR_RESET);
            } else if (level < 1 || level > 3) {
                printf(COLOR_RED "Invalid level selected. Defaulting to Medium (2).\n" COLOR_RESET);
                level = 2;
            }
            
            loadingAnimation("Generating Puzzle");
            int originalGrid[SIZE][SIZE];
            generatePuzzle(originalGrid, level);
            
            printf(COLOR_CYAN "\nGenerated Puzzle:\n" COLOR_RESET);
            printGrid(originalGrid);
            
            int mode;
            printf(COLOR_CYAN "\nChoose Mode:\n" COLOR_RESET);
            printf("1. Interactive Play\n");
            printf("2. Auto Solve\n");
            printf(COLOR_YELLOW "Mode: " COLOR_RESET);
            if (scanf("%d", &mode) != 1) {
                clearInputBuffer();
                mode = 2;
                printf(COLOR_RED "Invalid input. Defaulting to Auto Solve (2).\n" COLOR_RESET);
            }
            
            if (mode == 1) {
                clearScreen();
                interactivePlay(originalGrid);
            } else if (mode == 2) {
                loadingAnimation("Running Solver Matrix");
                int solveGrid[SIZE][SIZE];
                copyGrid(originalGrid, solveGrid);
                if (solveSudoku(solveGrid)) {
                    printf(COLOR_GREEN "\nSolved Puzzle:\n" COLOR_RESET);
                    printGrid(solveGrid);
                } else {
                    printf(COLOR_RED "\nNo solution exists for this puzzle!\n" COLOR_RESET);
                }
            } else {
                printf(COLOR_RED "Invalid mode.\n" COLOR_RESET);
            }
            
        } else if (choice == 2) {
            int originalGrid[SIZE][SIZE];
            inputCustomPuzzle(originalGrid);
            
            if (!isValidSudoku(originalGrid)) {
                printf(COLOR_RED "\nError: The given puzzle is incorrect (violates Sudoku rules). Please input a correct puzzle.\n" COLOR_RESET);
                continue;
            }
            
            // Pre-validate that the custom puzzle actually has a mathematical solution
            int testGrid[SIZE][SIZE];
            copyGrid(originalGrid, testGrid);
            if (!solveSudoku(testGrid)) {
                printf(COLOR_RED "\nError: The given puzzle is incorrect (no valid solution exists). Please input a correct puzzle.\n" COLOR_RESET);
                continue;
            }
            
            printf(COLOR_CYAN "\nOriginal Puzzle:\n" COLOR_RESET);
            printGrid(originalGrid);
            
            int mode;
            printf(COLOR_CYAN "\nChoose Mode:\n" COLOR_RESET);
            printf("1. Interactive Play\n");
            printf("2. Auto Solve\n");
            printf(COLOR_YELLOW "Mode: " COLOR_RESET);
            if (scanf("%d", &mode) != 1) {
                clearInputBuffer();
                mode = 2;
                printf(COLOR_RED "Invalid input. Defaulting to Auto Solve (2).\n" COLOR_RESET);
            }
            
            if (mode == 1) {
                clearScreen();
                interactivePlay(originalGrid);
            } else if (mode == 2) {
                loadingAnimation("Running Solver Matrix");
                int solveGrid[SIZE][SIZE];
                copyGrid(originalGrid, solveGrid);
                if (solveSudoku(solveGrid)) {
                    printf(COLOR_GREEN "\nSolved Puzzle:\n" COLOR_RESET);
                    printGrid(solveGrid);
                } else {
                    printf(COLOR_RED "\nNo solution exists for the provided puzzle!\n" COLOR_RESET);
                }
            } else {
                printf(COLOR_RED "Invalid mode.\n" COLOR_RESET);
            }
            
        } else if (choice == 3) {
            printf(COLOR_GREEN "Exiting... Goodbye, %s!\n" COLOR_RESET, playerName);
        } else {
            printf(COLOR_RED "Invalid choice. Please try again.\n" COLOR_RESET);
        }
    } while (choice != 3);
    
    return 0;
}

// Utility to clear input buffer to prevent infinite loops on bad input
void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

// Clears the terminal screen like a real GUI app
void clearScreen() {
    // ANSI escape code to clear screen and move cursor to home position
    printf("\033[2J\033[H");
}

// Adds a delayed typing/loading effect
void loadingAnimation(const char* text) {
    printf(COLOR_YELLOW "%s" COLOR_RESET, text);
    for (int i = 0; i < 3; i++) {
        printf(COLOR_YELLOW "." COLOR_RESET);
        fflush(stdout);
        // Cross-platform delay using clock()
        clock_t start_time = clock();
        while (clock() < start_time + (CLOCKS_PER_SEC / 3)); 
    }
    printf("\n");
}

// Prints the 9x9 Sudoku grid with proper formatting
void printGrid(int grid[SIZE][SIZE]) {
    printf(COLOR_CYAN "+-------+-------+-------+\n" COLOR_RESET);
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (j % 3 == 0) printf(COLOR_CYAN "| " COLOR_RESET);
            if (grid[i][j] == 0)
                printf(COLOR_MAGENTA ". " COLOR_RESET);
            else
                printf(COLOR_GREEN "%d " COLOR_RESET, grid[i][j]);
        }
        printf(COLOR_CYAN "|\n" COLOR_RESET);
        if ((i + 1) % 3 == 0) {
            printf(COLOR_CYAN "+-------+-------+-------+\n" COLOR_RESET);
        }
    }
}

// Checks if it's safe to place 'num' at grid[row][col]
bool isSafe(int grid[SIZE][SIZE], int row, int col, int num) {
    // Check row for duplicate
    for (int x = 0; x < SIZE; x++) {
        if (grid[row][x] == num) return false;
    }
    
    // Check column for duplicate
    for (int x = 0; x < SIZE; x++) {
        if (grid[x][col] == num) return false;
    }
    
    // Check 3x3 sub-grid for duplicate
    int startRow = row - row % 3, startCol = col - col % 3;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (grid[i + startRow][j + startCol] == num) return false;
        }
    }
    
    return true;
}

// Finds the first empty location in the grid (represented by 0)
bool findEmptyLocation(int grid[SIZE][SIZE], int *row, int *col) {
    for (*row = 0; *row < SIZE; (*row)++) {
        for (*col = 0; *col < SIZE; (*col)++) {
            if (grid[*row][*col] == 0)
                return true;
        }
    }
    return false;
}

// Recursive function to solve the Sudoku using backtracking
bool solveSudoku(int grid[SIZE][SIZE]) {
    int row, col;
    
    // Base Case: If there are no empty locations, the puzzle is solved.
    if (!findEmptyLocation(grid, &row, &col))
        return true; 
        
    // Try placing numbers 1 to 9 in the empty location
    for (int num = 1; num <= 9; num++) {
        // Optimization: Early pruning by checking constraints before placing
        if (isSafe(grid, row, col, num)) {
            // Make tentative assignment
            grid[row][col] = num;
            
            // Recurse to try filling the rest of the grid
            if (solveSudoku(grid))
                return true; // Success! Return true up the call stack
                
            // Failure: If placing 'num' didn't lead to a solution, backtrack.
            // Reset the cell and try the next number.
            grid[row][col] = 0; 
        }
    }
    
    // If no number 1-9 works, trigger backtracking to the previous cell
    return false;
}

// Validates the initial state of the puzzle (no duplicates in fixed cells)
bool isValidSudoku(int grid[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (grid[i][j] != 0) {
                int num = grid[i][j];
                grid[i][j] = 0; // Temporarily remove to check safety
                if (!isSafe(grid, i, j, num)) {
                    grid[i][j] = num; // Restore before returning false
                    return false;
                }
                grid[i][j] = num; // Restore
            }
        }
    }
    return true;
}

// Utility to copy grid contents
void copyGrid(int src[SIZE][SIZE], int dest[SIZE][SIZE]) {
    for(int i=0; i<SIZE; i++)
        for(int j=0; j<SIZE; j++)
            dest[i][j] = src[i][j];
}

// Generates a random number between 0 and num-1
int randomGenerator(int num) {
    return rand() % num;
}

// Fills a 3x3 block with random numbers 1-9 without duplicates
void fillBox(int grid[SIZE][SIZE], int rowStart, int colStart) {
    int nums[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    
    // Fisher-Yates shuffle algorithm for array
    for (int i = 8; i > 0; i--) {
        int r = randomGenerator(i + 1);
        int temp = nums[i];
        nums[i] = nums[r];
        nums[r] = temp;
    }
    
    int idx = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            grid[rowStart + i][colStart + j] = nums[idx++];
        }
    }
}

// Fills the main diagonal 3x3 matrices which are independent of each other
void fillDiagonal(int grid[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i = i + 3) {
        fillBox(grid, i, i);
    }
}

// Removes a specified number of digits from the grid to create a puzzle
void removeDigits(int grid[SIZE][SIZE], int count) {
    while (count != 0) {
        int cellId = randomGenerator(SIZE * SIZE);
        int i = cellId / SIZE;
        int j = cellId % SIZE;
        if (grid[i][j] != 0) {
            grid[i][j] = 0;
            count--;
        }
    }
}

// Orchestrates the puzzle generation based on difficulty
void generatePuzzle(int grid[SIZE][SIZE], int difficulty) {
    // Clear grid first
    for(int i=0; i<SIZE; i++)
        for(int j=0; j<SIZE; j++)
            grid[i][j] = 0;
            
    // Fill diagonal boxes and solve the rest to get a complete valid Sudoku
    fillDiagonal(grid);
    solveSudoku(grid); 
    
    // Remove numbers based on difficulty level
    int cellsToRemove = 30; // Default: Easy (leaves 51 clues)
    if (difficulty == 2) cellsToRemove = 45; // Medium (leaves 36 clues)
    if (difficulty == 3) cellsToRemove = 55; // Hard (leaves 26 clues)
    
    removeDigits(grid, cellsToRemove);
}

// Handles user interactions for playing the game manually
void interactivePlay(int originalGrid[SIZE][SIZE]) {
    int grid[SIZE][SIZE];
    bool fixedCells[SIZE][SIZE];
    copyGrid(originalGrid, grid);
    
    // Mark fixed cells so user can't overwrite them
    for(int i=0; i<SIZE; i++) {
        for(int j=0; j<SIZE; j++) {
            fixedCells[i][j] = (originalGrid[i][j] != 0);
        }
    }
    
    while(true) {
        clearScreen();
        printf(COLOR_CYAN "\n--- Interactive Mode ---\n" COLOR_RESET);
        printGrid(grid);
        
        int r, c, num;
        printf(COLOR_YELLOW "Enter row (1-9), column (1-9), and number (1-9) to place\n[Enter 0 0 0 to quit/solve]: " COLOR_RESET);
        if (scanf("%d %d %d", &r, &c, &num) != 3) {
            clearInputBuffer();
            printf(COLOR_RED "Invalid input format. Please try again.\n" COLOR_RESET);
            loadingAnimation(""); // Small delay to let user read error
            continue;
        }
        
        if (r == 0 && c == 0 && num == 0) {
            printf(COLOR_YELLOW "Exiting interactive mode.\n" COLOR_RESET);
            int solveChoice;
            printf("Would you like to see the solution? " COLOR_GREEN "(1 for Yes, 0 for No): " COLOR_RESET);
            if (scanf("%d", &solveChoice) != 1) {
                clearInputBuffer();
            } else if (solveChoice == 1) {
                loadingAnimation("Calculating");
                int solveGrid[SIZE][SIZE];
                copyGrid(originalGrid, solveGrid); // Solve from original to guarantee correctness
                if(solveSudoku(solveGrid)) {
                    printf(COLOR_GREEN "\nSolution:\n" COLOR_RESET);
                    printGrid(solveGrid);
                } else {
                    printf(COLOR_RED "This puzzle has no solution.\n" COLOR_RESET);
                }
            }
            break;
        }
        
        if (r < 1 || r > 9 || c < 1 || c > 9 || num < 1 || num > 9) {
            printf(COLOR_RED "Invalid input! Please enter values between 1 and 9.\n" COLOR_RESET);
            loadingAnimation("");
            continue;
        }
        
        r--; c--; // Adjust to 0-indexed for internal array access
        
        if (fixedCells[r][c]) {
            printf(COLOR_RED "Error: Cell (%d, %d) is a clue and cannot be modified.\n" COLOR_RESET, r+1, c+1);
            loadingAnimation("");
            continue;
        }
        
        // Temporarily clear cell to check if placing 'num' is safe
        int temp = grid[r][c];
        grid[r][c] = 0;
        if (isSafe(grid, r, c, num)) {
            grid[r][c] = num;
        } else {
            grid[r][c] = temp;
            printf(COLOR_RED "Invalid move! Placing %d at (%d, %d) violates Sudoku rules.\n" COLOR_RESET, num, r+1, c+1);
            loadingAnimation("");
        }
        
        // Check if game is completely solved
        int emptyRow, emptyCol;
        if (!findEmptyLocation(grid, &emptyRow, &emptyCol)) {
            clearScreen();
            printf(COLOR_GREEN "\n=========================================\n");
            printf("  🎉 CONGRATULATIONS! PUZZLE SOLVED 🎉   \n");
            printf("=========================================\n" COLOR_RESET);
            printGrid(grid);
            return;
        }
    }
}

// Allows user to input a custom 9x9 grid
void inputCustomPuzzle(int grid[SIZE][SIZE]) {
    printf("Enter the 9x9 Sudoku puzzle (use 0 for empty cells):\n");
    printf("You can enter row by row, separated by spaces.\n");
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (scanf("%d", &grid[i][j]) != 1) {
                printf("Invalid input detected. Setting remaining cells to 0.\n");
                clearInputBuffer();
                grid[i][j] = 0;
            }
            // Enforce domain constraints securely
            if(grid[i][j] < 0 || grid[i][j] > 9) {
                grid[i][j] = 0; 
            }
        }
    }
}