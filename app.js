/**
 * Sudoku Master - Application Logic
 * Handles routing, economy, and client-side Sudoku generation and validation.
 */

class SudokuApp {
    constructor() {
        // Global App State
        this.state = {
            user: null,
            coins: 0,
            bestTime: null,
            timeElapsed: 0,
            timerInterval: null,
            currentView: 'view-signup',
            board: [],          // The user's current board
            solution: [],       // The perfect solved board for reference
            fixedCells: [],     // Boolean grid showing clues
            selectedCell: null,
            isCustomInputMode: false,
            onModalClose: null,
            difficultyInfo: {
                'EASY': 30,     // Blanks
                'MEDIUM': 45,
                'HARD': 55
            }
        };

        this.initEventListeners();
        this.generateNumpad();
    }

    // --- 1. Event Listeners & UI initialization ---
    initEventListeners() {
        document.getElementById('theme-toggle').addEventListener('click', () => {
            document.body.classList.toggle('dark-mode');
            const icon = document.querySelector('#theme-toggle i');
            if (document.body.classList.contains('dark-mode')) {
                icon.classList.replace('fa-sun', 'fa-moon');
            } else {
                icon.classList.replace('fa-moon', 'fa-sun');
            }
        });

        document.getElementById('logout-btn').addEventListener('click', () => {
            this.logout();
        });
        
        // Handle keyboard inputs for the Sudoku grid
        document.addEventListener('keydown', (e) => {
            if (this.state.currentView !== 'view-game') return;
            
            // Keyboard Navigation (Arrow Keys)
            if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.key)) {
                e.preventDefault(); // Prevent scrolling the page
                let r = 0, c = 0; // Default to top-left if nothing is selected
                
                if (this.state.selectedCell) {
                    r = this.state.selectedCell.r;
                    c = this.state.selectedCell.c;
                    if (e.key === 'ArrowUp') r = Math.max(0, r - 1);
                    else if (e.key === 'ArrowDown') r = Math.min(8, r + 1);
                    else if (e.key === 'ArrowLeft') c = Math.max(0, c - 1);
                    else if (e.key === 'ArrowRight') c = Math.min(8, c + 1);
                }
                
                this.selectCell(r, c);
                return;
            }
            
            if (!this.state.selectedCell) return;

            if (e.key >= '1' && e.key <= '9') {
                this.placeNumber(parseInt(e.key));
            } else if (e.key === 'Backspace' || e.key === 'Delete') {
                this.placeNumber(0); // 0 acts as empty
            }
        });
    }

    generateNumpad() {
        const numpad = document.getElementById('numpad');
        numpad.innerHTML = '';
        for (let i = 1; i <= 9; i++) {
            const btn = document.createElement('button');
            btn.className = 'btn num-btn';
            btn.innerText = i;
            btn.onclick = () => this.placeNumber(i);
            numpad.appendChild(btn);
        }
    }

    // --- 2. Routing & SPA View Management ---
    switchView(viewId) {
        // Hide all views
        document.querySelectorAll('.view').forEach(v => {
            v.classList.remove('active-view', 'slide-in');
        });
        
        // Show target view
        const target = document.getElementById(viewId);
        target.classList.add('active-view', 'slide-in');
        this.state.currentView = viewId;

        // Toggle Global Header visibility
        const header = document.getElementById('main-header');
        if (viewId === 'view-signup' || viewId === 'view-login') {
            header.classList.add('hidden');
        } else {
            header.classList.remove('hidden');
        }
    }

    showModal(title, desc, onClose = null) {
        document.getElementById('modal-title').innerText = title;
        document.getElementById('modal-desc').innerText = desc;
        document.getElementById('modal-overlay').classList.add('active');
        this.state.onModalClose = onClose;
    }

    closeModal() {
        document.getElementById('modal-overlay').classList.remove('active');
        if (this.state.onModalClose) {
            this.state.onModalClose();
            this.state.onModalClose = null;
        }
    }

    showLeaderboard() {
        this.switchView('view-leaderboard');
        const usersDB = JSON.parse(localStorage.getItem('neonSudokuDB')) || {};
        const players = Object.keys(usersDB).map(username => ({
            username,
            ...usersDB[username]
        }));

        // Sort players:
        // 1. By bestTime (ascending, nulls go to the bottom)
        // 2. By coins (descending) as a tie-breaker
        players.sort((a, b) => {
            if (a.bestTime === null && b.bestTime === null) return b.coins - a.coins;
            if (a.bestTime === null) return 1; // a goes after b
            if (b.bestTime === null) return -1; // b goes after a
            if (a.bestTime !== b.bestTime) return a.bestTime - b.bestTime;
            return b.coins - a.coins; // Tie-breaker
        });

        const leaderboardBody = document.getElementById('leaderboard-body');
        leaderboardBody.innerHTML = ''; // Clear previous entries

        if (players.length === 0) {
            leaderboardBody.innerHTML = `<tr><td colspan="4" style="text-align: center;">No players have registered yet.</td></tr>`;
            return;
        }

        players.forEach((player, index) => {
            const row = document.createElement('tr');
            
            row.innerHTML = `
                <td>${index + 1}</td>
                <td>${player.username}</td>
                <td>${this.formatTime(player.bestTime)}</td>
                <td>${player.coins}</td>
            `;
            
            leaderboardBody.appendChild(row);
        });
    }

    // --- 3. Authentication & Economy Simulation ---
    handleSignup() {
        const user = document.getElementById('signup-user').value;
        const pass = document.getElementById('signup-pass').value;
        if (user.length < 3 || pass.length < 3) {
            this.showModal('Error', 'Username and password must be at least 3 characters.');
            return;
        }
        
        // Simulate DB Registration via LocalStorage
        const usersDB = JSON.parse(localStorage.getItem('neonSudokuDB')) || {};
        if (usersDB[user]) {
            this.showModal('Error', 'Account already exists. Please login instead.');
            // Automatically switch to login and pre-fill the username
            this.switchView('view-login');
            document.getElementById('login-user').value = user;
            document.getElementById('login-pass').value = ''; // clear password
            return;
        }
        
        usersDB[user] = { password: pass, coins: 100, bestTime: null };
        localStorage.setItem('neonSudokuDB', JSON.stringify(usersDB));

        this.state.user = user;
        this.state.coins = 100;
        this.state.bestTime = null;
        
        this.updateCoins();
        this.updateHighScoreUI();
        this.switchView('view-home');
    }

    handleLogin() {
        const user = document.getElementById('login-user').value;
        const pass = document.getElementById('login-pass').value;
        if (user.length < 3) {
            this.showModal('Error', 'Invalid credentials.');
            return;
        }
        
        // Simulate DB fetch logic via LocalStorage
        const usersDB = JSON.parse(localStorage.getItem('neonSudokuDB')) || {};
        
        if (!usersDB[user]) {
            this.showModal('Error', 'Account does not exist. Please create the account first.');
            // Automatically switch to signup and pre-fill the username
            this.switchView('view-signup');
            document.getElementById('signup-user').value = user;
            document.getElementById('signup-pass').value = ''; // clear password
            return;
        }
        
        if (usersDB[user].password !== pass) {
            this.showModal('Error', 'Incorrect password.');
            return;
        }

        this.state.user = user;
        this.state.coins = usersDB[user].coins;
        this.state.bestTime = usersDB[user].bestTime || null;
        
        this.updateCoins();
        this.updateHighScoreUI();
        this.switchView('view-home');
    }

    logout() {
        this.state.user = null;
        this.state.coins = 0;
        this.state.bestTime = null;
        this.stopTimer();
        this.switchView('view-login');
    }

    updateCoins() {
        // Animate counter update
        const counter = document.getElementById('coin-count');
        counter.innerText = this.state.coins;
        counter.classList.add('glitch-text');
        setTimeout(() => counter.classList.remove('glitch-text'), 500);
    }

    modifyCoins(amount, reason) {
        if (this.state.coins + amount < 0) {
            this.showModal('Insufficient Coins', `You need more coins to ${reason}!`);
            return false;
        }
        this.state.coins += amount;
        this.updateCoins();
        
        // Persist coin updates to database
        if (this.state.user) {
            const usersDB = JSON.parse(localStorage.getItem('neonSudokuDB')) || {};
            if (usersDB[this.state.user]) {
                usersDB[this.state.user].coins = this.state.coins;
                localStorage.setItem('neonSudokuDB', JSON.stringify(usersDB));
            }
        }
        
        return true;
    }

    // --- 3.5 Timer & High Score Logic ---
    formatTime(seconds) {
        if (seconds === null || typeof seconds === 'undefined') return '--:--';
        const m = Math.floor(seconds / 60).toString().padStart(2, '0');
        const s = (seconds % 60).toString().padStart(2, '0');
        return `${m}:${s}`;
    }

    startTimer() {
        this.stopTimer();
        this.state.timeElapsed = 0;
        const timerEl = document.getElementById('game-timer');
        timerEl.innerText = '00:00';
        
        this.state.timerInterval = setInterval(() => {
            this.state.timeElapsed++;
            timerEl.innerText = this.formatTime(this.state.timeElapsed);
        }, 1000);
    }

    stopTimer() {
        if (this.state.timerInterval) {
            clearInterval(this.state.timerInterval);
            this.state.timerInterval = null;
        }
    }

    updateHighScoreUI() {
        document.getElementById('best-time-display').innerText = this.formatTime(this.state.bestTime);
    }

    saveBestTime() {
        if (this.state.user) {
            const usersDB = JSON.parse(localStorage.getItem('neonSudokuDB')) || {};
            if (usersDB[this.state.user]) {
                usersDB[this.state.user].bestTime = this.state.bestTime;
                localStorage.setItem('neonSudokuDB', JSON.stringify(usersDB));
            }
        }
    }

    // --- 4. Game Engine (Sudoku Core) ---
    startGame(difficulty) {
        this.state.isCustomInputMode = false;
        document.getElementById('btn-check').classList.remove('hidden');
        document.getElementById('btn-hint').classList.remove('hidden');
        document.getElementById('btn-auto-solve').classList.remove('hidden');
        document.getElementById('btn-proceed-solve').classList.add('hidden');
        document.getElementById('game-timer').innerText = '00:00';
        
        this.switchView('view-game');
        this.generatePuzzle(difficulty);
        this.startTimer();
    }

    startCustomPuzzle() {
        this.state.isCustomInputMode = true;
        this.state.board = Array.from({length: 9}, () => Array(9).fill(0));
        this.state.fixedCells = Array.from({length: 9}, () => Array(9).fill(false));
        this.state.solution = [];
        
        // Hide gameplay tools while the user is inputting their custom grid
        document.getElementById('btn-check').classList.add('hidden');
        document.getElementById('btn-hint').classList.add('hidden');
        document.getElementById('btn-auto-solve').classList.add('hidden');
        document.getElementById('btn-proceed-solve').classList.remove('hidden');
        document.getElementById('game-timer').innerText = '--:--';
        
        this.stopTimer(); // No timer for custom puzzles
        
        this.switchView('view-game');
        this.renderBoard();
        this.showModal('Custom Puzzle', 'Enter your puzzle clues, then click "Proceed to Solve".');
    }

    proceedToSolve() {
        if (!this.isValidPuzzle(this.state.board)) {
            this.showModal('Invalid Puzzle', 'The given puzzle is incorrect (violates Sudoku rules). Please input a correct puzzle.');
            return;
        }
        
        // Try to solve a copy to verify solvability and get the solution
        let testGrid = this.state.board.map(row => [...row]);
        if (!this.solveSudoku(testGrid)) {
            this.showModal('Unsolvable Puzzle', 'The given puzzle is incorrect (no valid solution exists). Please input a correct puzzle.');
            return;
        }
        
        // It is valid and solvable
        this.state.solution = testGrid;
        this.state.board = testGrid.map(row => [...row]);
        this.state.fixedCells = Array.from({length: 9}, () => Array(9).fill(true));
        
        this.state.isCustomInputMode = false;
        
        document.getElementById('btn-proceed-solve').classList.add('hidden');
        
        this.renderBoard();
        
        // Highlight all solved cells dynamically
        for (let r = 0; r < 9; r++) {
            for (let c = 0; c < 9; c++) {
                const cellEl = document.getElementById(`cell-${r}-${c}`);
                if (cellEl) cellEl.classList.add('novel-correct');
            }
        }
        
        this.showModal('Custom Puzzle Solved', 'The custom puzzle has been successfully solved!', () => {
            this.switchView('view-mode-select');
        });
    }

    abandonGame() {
        this.stopTimer();
        this.switchView('view-mode-select');
        this.state.selectedCell = null;
    }

    // Uses JS Backtracking matching the C logic provided in specifications
    generatePuzzle(difficulty) {
        // Initialize empty grids
        let grid = Array.from({length: 9}, () => Array(9).fill(0));
        
        // Fill diagonal 3x3 blocks for randomness
        for (let i = 0; i < 9; i += 3) {
            this.fillBox(grid, i, i);
        }
        
        // Solve the rest to create a valid complete board
        this.solveSudoku(grid);
        
        // Save the perfect solution to state
        this.state.solution = grid.map(row => [...row]);
        
        // Remove numbers based on difficulty
        let blanks = this.state.difficultyInfo[difficulty];
        let puzzleGrid = grid.map(row => [...row]);
        while(blanks > 0) {
            let r = Math.floor(Math.random() * 9);
            let c = Math.floor(Math.random() * 9);
            if (puzzleGrid[r][c] !== 0) {
                puzzleGrid[r][c] = 0;
                blanks--;
            }
        }
        
        this.state.board = puzzleGrid;
        this.state.fixedCells = puzzleGrid.map(row => row.map(val => val !== 0));
        this.renderBoard();
    }

    fillBox(grid, rowStart, colStart) {
        let nums = [1, 2, 3, 4, 5, 6, 7, 8, 9];
        nums.sort(() => Math.random() - 0.5); // Shuffle
        let idx = 0;
        for (let i = 0; i < 3; i++) {
            for (let j = 0; j < 3; j++) {
                grid[rowStart + i][colStart + j] = nums[idx++];
            }
        }
    }

    solveSudoku(grid) {
        let emptySpot = this.findEmptyLocation(grid);
        if (!emptySpot) return true; // Solved
        
        let [r, c] = emptySpot;
        for (let num = 1; num <= 9; num++) {
            if (this.isSafe(grid, r, c, num)) {
                grid[r][c] = num;
                if (this.solveSudoku(grid)) return true;
                grid[r][c] = 0; // Backtrack
            }
        }
        return false;
    }

    findEmptyLocation(grid) {
        for (let r = 0; r < 9; r++) {
            for (let c = 0; c < 9; c++) {
                if (grid[r][c] === 0) return [r, c];
            }
        }
        return null;
    }

    isSafe(grid, row, col, num) {
        // Row & Col
        for (let x = 0; x < 9; x++) {
            if (grid[row][x] === num || grid[x][col] === num) return false;
        }
        // 3x3 Box
        let startRow = row - row % 3;
        let startCol = col - col % 3;
        for (let i = 0; i < 3; i++) {
            for (let j = 0; j < 3; j++) {
                if (grid[i + startRow][j + startCol] === num) return false;
            }
        }
        return true;
    }

    isValidPuzzle(grid) {
        for (let r = 0; r < 9; r++) {
            for (let c = 0; c < 9; c++) {
                if (grid[r][c] !== 0) {
                    let val = grid[r][c];
                    grid[r][c] = 0; // Temporarily unset to check constraints
                    if (!this.isSafe(grid, r, c, val)) {
                        grid[r][c] = val;
                        return false;
                    }
                    grid[r][c] = val;
                }
            }
        }
        return true;
    }

    // --- 5. UI Rendering and Game Interaction ---
    renderBoard() {
        const gridDiv = document.getElementById('sudoku-grid');
        gridDiv.innerHTML = '';
        this.state.selectedCell = null;

        for (let r = 0; r < 9; r++) {
            for (let c = 0; c < 9; c++) {
                const cellDiv = document.createElement('div');
                cellDiv.className = 'cell';
                cellDiv.dataset.r = r;
                cellDiv.dataset.c = c;
                cellDiv.id = `cell-${r}-${c}`;
                
                if (this.state.fixedCells[r][c]) {
                    cellDiv.classList.add('fixed');
                    cellDiv.innerText = this.state.board[r][c];
                } else {
                    if (this.state.board[r][c] !== 0) {
                        cellDiv.innerText = this.state.board[r][c];
                    }
                    cellDiv.onclick = () => this.selectCell(r, c);
                }
                gridDiv.appendChild(cellDiv);
            }
        }
    }

    selectCell(r, c) {
        // Clear previous selection
        document.querySelectorAll('.cell').forEach(el => {
            el.classList.remove('selected', 'novel-correct', 'novel-incorrect');
        });
        
        const targetId = `cell-${r}-${c}`;
        const targetEl = document.getElementById(targetId);
        targetEl.classList.add('selected');
        this.state.selectedCell = { r, c, el: targetEl };
    }

    placeNumber(num) {
        if (!this.state.selectedCell) return;
        
        const { r, c, el } = this.state.selectedCell;
        
        // Strictly validate each user move against Sudoku rules dynamically
        if (num !== 0) {
            let temp = this.state.board[r][c];
            this.state.board[r][c] = 0; // Temporarily clear to check constraints
            
            if (!this.isSafe(this.state.board, r, c, num)) {
                this.state.board[r][c] = temp; // Restore previous state
                // Trigger visual error feedback
                el.classList.add('novel-incorrect');
                setTimeout(() => el.classList.remove('novel-incorrect'), 400);
                return; // Prevent the illegal move
            }
            this.state.board[r][c] = temp; // Restore before proceeding
        }

        // Update logical state
        this.state.board[r][c] = num;
        
        // Update UI
        el.innerText = num === 0 ? '' : num;
        
        // Remove any old validation colors
        el.classList.remove('novel-correct', 'novel-incorrect');

        // Check Win Condition implicitly
        if (!this.state.isCustomInputMode) {
            this.checkWinCondition();
        }
    }

    checkWinCondition(isAutoSolve = false) {
        // Are there any empty spots left?
        if (this.findEmptyLocation(this.state.board) !== null) return;
        
        this.stopTimer();
        
        if (isAutoSolve) {
            this.showModal('Auto Solved', 'The puzzle has been automatically solved. No time records or win rewards are given for this action.', () => {
                this.switchView('view-mode-select');
            });
        } else {
            let baseCoins = 100;
            let bonusCoins = 0;
            
            if (this.state.timeElapsed <= 300) { // 300 seconds = 5 minutes
                bonusCoins = 20;
            }
            
            let totalCoins = baseCoins + bonusCoins;
            this.modifyCoins(totalCoins, 'win reward');
            
            let isNewBest = false;
            
            // Check for new High Score (Best Time)
            if (this.state.bestTime === null || this.state.timeElapsed < this.state.bestTime) {
                this.state.bestTime = this.state.timeElapsed;
                this.saveBestTime();
                this.updateHighScoreUI();
                isNewBest = true;
            }
            
            let timeText = `Current Time: ${this.formatTime(this.state.timeElapsed)}`;
            let bestText = `Best Time: ${this.formatTime(this.state.bestTime)}`;
            let recordText = '';
            
            if (isNewBest) {
                recordText = '\n\n🎉 NEW BEST TIME RECORD! 🎉';
                this.triggerFlowerFall();
            }
            
            let rewardMsg = `Puzzle solved! +${baseCoins} Coins added to your balance.`;
            if (bonusCoins > 0) {
                rewardMsg += `\n⭐ +${bonusCoins} Speed Bonus (under 5 minutes)!`;
            }
            
            this.showModal('Puzzle Solved', `${rewardMsg}\n\n${timeText}\n${bestText}${recordText}`, () => {
                this.switchView('view-mode-select');
            });
        }
    }

    clearUserInputs() {
        for (let r = 0; r < 9; r++) {
            for (let c = 0; c < 9; c++) {
                // Only clear non-fixed cells (i.e., user's answers)
                if (!this.state.fixedCells[r][c]) {
                    // Update logical board state
                    this.state.board[r][c] = 0;

                    // Update the UI
                    const cellEl = document.getElementById(`cell-${r}-${c}`);
                    if (cellEl) {
                        cellEl.innerText = '';
                        cellEl.classList.remove('novel-correct', 'novel-incorrect');
                    }
                }
            }
        }
        this.showModal('Board Cleared', 'All your answers have been removed.');
    }

    // --- 6. Tool Systems (Monetized Features) ---

    // Option: Reveal Hint (-10 coins)
    useHint() {
        if (!this.state.selectedCell) {
            this.showModal('Info', 'Select an empty cell first to receive a hint.');
            return;
        }
        
        const { r, c } = this.state.selectedCell;
        if (this.state.fixedCells[r][c] || this.state.board[r][c] === this.state.solution[r][c]) {
            this.showModal('Info', 'This cell is already correct.');
            return;
        }

        if (this.modifyCoins(-10, 'buy a hint')) {
            const correctNumber = this.state.solution[r][c];
            this.placeNumber(correctNumber);
            
            // Highlight it as correct
            this.state.selectedCell.el.classList.add('novel-correct');
            
            // Lock the cell so no new changes can be made
            this.state.fixedCells[r][c] = true;
            this.state.selectedCell.el.classList.add('fixed');
            this.state.selectedCell.el.onclick = null;
            this.state.selectedCell.el.classList.remove('selected');
            this.state.selectedCell = null;
        }
    }

    // Option: Novel Check (-5 coins)
    // Colors all user-filled cells green if correct, red if incorrect.
    useCheck() {
        let hasInput = false;
        for(let r=0; r<9; r++) {
            for(let c=0; c<9; c++) {
                if(!this.state.fixedCells[r][c] && this.state.board[r][c] !== 0) hasInput = true;
            }
        }

        if(!hasInput) {
            this.showModal('Info', 'You haven\'t placed any numbers to check yet.');
            return;
        }

        if (this.modifyCoins(-5, 'use Novel Check')) {
            for (let r = 0; r < 9; r++) {
                for (let c = 0; c < 9; c++) {
                    // Only evaluate cells the user has altered
                    if (!this.state.fixedCells[r][c] && this.state.board[r][c] !== 0) {
                        const el = document.getElementById(`cell-${r}-${c}`);
                        el.classList.remove('novel-correct', 'novel-incorrect');
                        
                        if (this.state.board[r][c] === this.state.solution[r][c]) {
                            el.classList.add('novel-correct');
                        } else {
                            el.classList.add('novel-incorrect');
                        }
                    }
                }
            }
        }
    }

    // Option: Auto Solve (-100 coins)
    useAutoSolve() {
        if (this.modifyCoins(-100, 'use Auto Solve')) {
            for (let r = 0; r < 9; r++) {
                for (let c = 0; c < 9; c++) {
                    if (!this.state.fixedCells[r][c] && this.state.board[r][c] !== this.state.solution[r][c]) {
                        this.state.board[r][c] = this.state.solution[r][c];
                        const el = document.getElementById(`cell-${r}-${c}`);
                        el.innerText = this.state.solution[r][c];
                        el.classList.add('novel-correct');
                        
                        this.state.fixedCells[r][c] = true;
                        el.classList.add('fixed');
                        el.onclick = null;
                    }
                }
            }
            this.checkWinCondition(true); // Pass true to prevent win reward
        }
    }

    triggerFlowerFall() {
        const emojis = ['🌸', '🌺', '🌼', '✨', '🎉', '🌟'];
        for (let i = 0; i < 50; i++) {
            setTimeout(() => {
                const flower = document.createElement('div');
                flower.className = 'flower';
                flower.innerText = emojis[Math.floor(Math.random() * emojis.length)];
                flower.style.left = Math.random() * 100 + 'vw';
                flower.style.animationDuration = (Math.random() * 2 + 2) + 's'; // 2s to 4s duration
                document.body.appendChild(flower);
                
                // Remove element after animation to keep the DOM clean
                setTimeout(() => {
                    flower.remove();
                }, 4000);
            }, i * 50); // Stagger the creation for a constant stream
        }
    }
}

// Boot Application
const app = new SudokuApp();