# CMPM 123 - Connect Four Implementation

**Author:** Miga Damdinbazar
**Platform:** macOS (Darwin 23.3.0)
**Date:** February 13, 2026

## What I Did

Implemented a fully functional Connect Four game using the provided multi-game framework. The game supports both 2-player mode and vs AI mode. Players drop pieces into a 7×6 grid and try to connect 4 in a row horizontally, vertically, or diagonally.

## Features

- 7×6 grid with visual squares
- Piece-dropping mechanics (pieces fall to lowest available position)
- Win detection for all 4 directions (horizontal, vertical, 2 diagonals)
- Draw detection when board is full
- AI opponent using negamax with alpha-beta pruning
- Reset button to start a new game
- State serialization
- Proper memory cleanup

## How It Works

The game uses the new Grid-based framework. ConnectFour inherits from the base Game class and implements all the required abstract methods. The framework already had TicTacToe, Checkers, and Othello implemented, and I added Connect Four as the fourth game option.

### Game Flow

Player 0 (Red) goes first. Player 1 (Yellow/AI) goes second. You click any square in a column and your piece automatically drops to the lowest available position in that column. After each move, the game checks if someone won or if it's a draw.

When someone wins, it shows "Winner: 0" or "Winner: 1" in the Settings panel. When it's a draw, it shows "Winner: -1".

### Main Implementation

The core setup is in `setUpBoard()` which creates the 7×6 grid:

```cpp
void ConnectFour::setUpBoard()
{
    setNumberOfPlayers(2);
    _gameOptions.rowX = COLS;  // 7
    _gameOptions.rowY = ROWS;  // 6
    _lastAIMove = 0;

    _grid->initializeSquares(80, "square.png");

    if (gameHasAI()) {
        setAIPlayer(AI_PLAYER);
    }

    startGame();
}
```

The Grid class handles all the positioning automatically with 80 pixel spacing between squares.

And `actionForEmptyHolder()` handles the piece-dropping mechanic:

```cpp
bool ConnectFour::actionForEmptyHolder(BitHolder &holder)
{
    ChessSquare* square = dynamic_cast<ChessSquare*>(&holder);
    if (!square) return false;

    int clickedCol = square->getColumn();
    int targetRow = getLowestEmptyRow(clickedCol);  // Find bottom-most empty row

    if (targetRow == -1) return false;  // Column is full

    ChessSquare* targetSquare = _grid->getSquare(clickedCol, targetRow);
    if (!targetSquare || targetSquare->bit()) return false;

    Bit *bit = PieceForPlayer(getCurrentPlayer()->playerNumber() == 0 ? HUMAN_PLAYER : AI_PLAYER);
    if (bit) {
        bit->setPosition(targetSquare->getPosition());
        targetSquare->setBit(bit);
        endTurn();
        return true;
    }

    return false;
}
```

The key difference from TicTacToe is that you can click any square in a column, but the piece always falls to the lowest available position. I made a helper function `getLowestEmptyRow()` that searches from row 5 (bottom) up to row 0 (top) to find where the piece should go.

### Win Detection

Connect Four needs to check 4 directions instead of TicTacToe's 8 fixed patterns. I made a `checkDirection()` helper that counts consecutive pieces in any direction:

```cpp
bool ConnectFour::checkDirection(int col, int row, int deltaCol, int deltaRow, Player* player)
{
    if (!player) return false;

    int count = 0;

    // Count in positive direction (e.g., right, down)
    for (int i = 0; i < 4; i++) {
        int checkCol = col + (i * deltaCol);
        int checkRow = row + (i * deltaRow);
        if (ownerAt(checkCol, checkRow) == player) {
            count++;
        } else {
            break;
        }
    }

    if (count >= 4) return true;

    // Count in negative direction too (e.g., left, up)
    for (int i = 1; i < 4; i++) {
        int checkCol = col - (i * deltaCol);
        int checkRow = row - (i * deltaRow);
        if (ownerAt(checkCol, checkRow) == player) {
            count++;
        } else {
            break;
        }
    }

    return count >= 4;
}
```

Then `checkForWinner()` loops through every square and checks all 4 directions from that square:

```cpp
Player* ConnectFour::checkForWinner()
{
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            Player* player = ownerAt(col, row);
            if (!player) continue;

            if (checkDirection(col, row, 1, 0, player) ||   // Horizontal
                checkDirection(col, row, 0, 1, player) ||   // Vertical
                checkDirection(col, row, 1, 1, player) ||   // Diagonal down-right
                checkDirection(col, row, 1, -1, player))    // Diagonal up-right
                return player;
        }
    }
    return nullptr;
}
```

## AI - Negamax with Alpha-Beta Pruning

The AI always plays as Player 1 (Yellow), so you play as Player 0 (Red) and go first. It uses negamax with alpha-beta pruning, searching 4 moves deep.

### How Negamax Works

Negamax is basically minimax but simpler to code. The idea is that in a zero-sum game, your gain is the opponent's loss. So instead of having separate max/min functions, you just negate the score when switching players:

```cpp
int score = -negamax(state, depth - 1, -beta, -alpha, opponentColor);
```

The negation flips the perspective. If the opponent gets +100, that's -100 for us.

### Why Alpha-Beta Pruning

Connect Four has a huge game tree - way bigger than TicTacToe. Without pruning, searching more than 2-3 moves deep would take forever. Alpha-beta lets us skip branches that can't possibly be better than what we've already found:

```cpp
if (alpha >= beta) {
    break;  // This branch can't improve our best move, skip it
}
```

With pruning at depth 4, the AI is pretty challenging but still beatable.

### Implementation Details

The AI doesn't touch the real game board during search. It works on the state string (42 characters: '0' = empty, '1' = red, '2' = yellow). I made helper functions to manipulate the string:

- `isValidMove(state, col)` - Checks if column has room
- `makeMove(state, col, player)` - Simulates dropping a piece
- `undoMove(state, col)` - Removes the top piece
- `checkWinnerInState(state)` - Checks who won in the simulated state

The evaluation function scores positions:
- Immediate win: +10,000
- Three in a row with one empty: +100
- Two in a row with two empty: +10
- Must block opponent's three: +90
- Center column pieces: +3 (good Connect Four strategy)

`updateAI()` tries all 7 columns, runs negamax on each, and picks the best one:

```cpp
void ConnectFour::updateAI()
{
    if (_lastAIMove == getCurrentTurnNo()) return;  // Already moved this turn
    _lastAIMove = getCurrentTurnNo();

    std::string state = stateString();
    int bestCol = -1;
    int bestScore = -999999;

    for (int col = 0; col < COLS; col++) {
        if (!isValidMove(state, col)) continue;

        makeMove(state, col, 2);  // AI is color 2
        int score = -negamax(state, 4, -999999, 999999, 1);  // Depth 4
        undoMove(state, col);

        if (score > bestScore) {
            bestScore = score;
            bestCol = col;
        }
    }

    // Make the actual move on the real board
    if (bestCol != -1) {
        int row = getLowestEmptyRow(bestCol);
        ChessSquare* square = _grid->getSquare(bestCol, row);
        actionForEmptyHolder(*square);
    }
}
```

## Files I Added/Changed

**New Files:**
- `classes/ConnectFour.h` - Class definition, method declarations (~56 lines)
- `classes/ConnectFour.cpp` - All the game logic (~520 lines)

**Modified:**
- `Application.cpp` - Added ConnectFour include, added "Start Connect Four" button, added !gameOver check before calling updateAI()
- `CMakeLists.txt` - Added classes/ConnectFour.cpp to the executable

**No changes to:**
- Any of the base framework classes (Game, Grid, Bit, BitHolder, etc.)
- TicTacToe, Checkers, or Othello implementations

## Build Instructions (macOS)

The project uses CMake and requires OpenGL/GLFW:

```bash
cmake -S . -B build
cmake --build build
./build/demo
```

The game window opens automatically. Click "Start Connect Four" to play.

## Problems I Ran Into

**Problem 1: AI making multiple moves per turn**

When I first ran the game, the AI would immediately place 2 pieces when the game started - one on turn 0 and one on turn 1. This happened because `updateAI()` gets called every frame in the render loop, not just once per turn.

I fixed it by adding a `_lastAIMove` variable that tracks which turn the AI last moved on:

```cpp
void ConnectFour::updateAI()
{
    if (_lastAIMove == getCurrentTurnNo()) {
        return;  // Already moved this turn
    }
    _lastAIMove = getCurrentTurnNo();
    // ... rest of AI logic
}
```

Now it only moves once per turn even though the function gets called 60 times per second.

**Problem 2: Game continuing after AI wins**

When the AI won, it would keep making moves and the human player could still place pieces. The "Winner: 1" message would show but the game kept going.

The bug was in Application.cpp - it was calling `updateAI()` even after `gameOver` was true. I added a check:

```cpp
if (!gameOver && game->gameHasAI() && getCurrentPlayer()->isAIPlayer()) {
    game->updateAI();
}
```

Now the AI stops making moves once the game is over.

**Problem 3: Compiler error with backslash in comments**

Got a weird compiler error that said "expected expression" on a `return player;` line. The code looked totally fine but wouldn't compile.

Turns out I had backslash characters in my comments like `// Diagonal \` and the compiler was treating them as line continuation characters. Changed the comments to say "diagonal down-right" instead and it compiled fine.

## Design Choices

**Grid Layout:** Used the Grid class instead of a 2D array like the old TicTacToe did. The Grid class handles all the positioning automatically which is way cleaner.

**Piece Dropping:** Made it so you can click any square in a column and the piece falls to the bottom. This matches how real Connect Four works and feels more natural than having to click the exact bottom square.

**AI Depth:** Set to 4 moves deep. At depth 5 it was too slow (took a few seconds per move). At depth 3 it was too easy to beat. Depth 4 is the sweet spot.

**State String Format:** Used a 42-character string where '0' = empty, '1' = Player 0, '2' = Player 1. Goes left-to-right, top-to-bottom. Simple and easy to work with.

**Memory Management:** Used Grid's `forEachSquare()` iterator and called `destroyBit()` on each square. The framework handles reference counting so I don't have to manually delete anything.

## Testing

I tested:
- Horizontal wins (all 6 rows)
- Vertical wins (all 7 columns)
- Diagonal wins (both directions)
- Draw when board fills up
- Winning on the last move
- Trying to place in a full column (should block it)
- Reset button
- AI making reasonable moves
- AI blocking my three-in-a-row
- AI going for the win when it has three-in-a-row
- Beating the AI (it's possible but challenging)

Everything works correctly.

## Time Spent

About 6-7 hours total. Roughly 3 hours for the basic game logic, 3 hours for the AI, and another hour debugging the bugs above.

## References

- Looked at the existing TicTacToe.cpp and Checkers.cpp to understand the framework patterns
- Grid.h and Grid.cpp for understanding the Grid class API
- Wikipedia article on negamax: https://en.wikipedia.org/wiki/Negamax
- Wikipedia article on alpha-beta pruning: https://en.wikipedia.org/wiki/Alpha%E2%80%93beta_pruning

## GitHub

https://github.com/mdamdinb/cmpm123-connect4
