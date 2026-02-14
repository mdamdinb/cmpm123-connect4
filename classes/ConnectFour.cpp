#include "ConnectFour.h"

ConnectFour::ConnectFour()
{
    _grid = new Grid(COLS, ROWS);
    _lastAIMove = 0;
}

ConnectFour::~ConnectFour()
{
    delete _grid;
}

//
// Create a game piece for the given player
//
Bit* ConnectFour::PieceForPlayer(const int playerNumber)
{
    Bit *bit = new Bit();
    // Player 0 (human) gets red, Player 1 (AI) gets yellow
    bit->LoadTextureFromFile(playerNumber == AI_PLAYER ? "yellow.png" : "red.png");
    bit->setOwner(getPlayerAt(playerNumber == AI_PLAYER ? 1 : 0));
    bit->setGameTag(playerNumber == AI_PLAYER ? 2 : 1);
    return bit;
}

void ConnectFour::setUpBoard()
{
    setNumberOfPlayers(2);
    _gameOptions.rowX = COLS;
    _gameOptions.rowY = ROWS;
    _lastAIMove = 0;

    // Initialize the grid squares
    _grid->initializeSquares(80, "square.png");

    if (gameHasAI()) {
        setAIPlayer(AI_PLAYER);
    }

    startGame();
}

//
// Handle clicking on a square - drop piece to lowest position in that column
//
bool ConnectFour::actionForEmptyHolder(BitHolder &holder)
{
    // Get the column from the clicked square
    ChessSquare* square = dynamic_cast<ChessSquare*>(&holder);
    if (!square) {
        return false;
    }

    int clickedCol = square->getColumn();
    int clickedRow = square->getRow();

    // Find the lowest empty row in this column
    int targetRow = getLowestEmptyRow(clickedCol);

    // If column is full, can't place piece
    if (targetRow == -1) {
        return false;
    }

    // Get the target square
    ChessSquare* targetSquare = _grid->getSquare(clickedCol, targetRow);
    if (!targetSquare || targetSquare->bit()) {
        return false;
    }

    // Create piece for current player
    Bit *bit = PieceForPlayer(getCurrentPlayer()->playerNumber() == 0 ? HUMAN_PLAYER : AI_PLAYER);
    if (bit) {
        bit->setPosition(targetSquare->getPosition());
        targetSquare->setBit(bit);
        endTurn();
        return true;
    }

    return false;
}

bool ConnectFour::canBitMoveFrom(Bit &bit, BitHolder &src)
{
    // Can't move pieces in Connect Four
    return false;
}

bool ConnectFour::canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst)
{
    // Can't move pieces in Connect Four
    return false;
}

//
// Clean up all pieces when stopping the game
//
void ConnectFour::stopGame()
{
    _grid->forEachSquare([](ChessSquare* square, int x, int y) {
        square->destroyBit();
    });
}

//
// Helper: Get the owner of a piece at a specific position
//
Player* ConnectFour::ownerAt(int col, int row) const
{
    if (col < 0 || col >= COLS || row < 0 || row >= ROWS) {
        return nullptr;
    }

    auto square = _grid->getSquare(col, row);
    if (!square || !square->bit()) {
        return nullptr;
    }
    return square->bit()->getOwner();
}

//
// Helper: Find the lowest empty row in a column (where piece would fall to)
//
int ConnectFour::getLowestEmptyRow(int col) const
{
    if (col < 0 || col >= COLS) {
        return -1;
    }

    // Start from bottom (highest row number) and go up
    for (int row = ROWS - 1; row >= 0; row--) {
        auto square = _grid->getSquare(col, row);
        if (square && !square->bit()) {
            return row;
        }
    }

    return -1; // Column is full
}

//
// Helper: Check if a column is full
//
bool ConnectFour::isColumnFull(int col) const
{
    return getLowestEmptyRow(col) == -1;
}

//
// Helper: Check for 4 in a row in a specific direction
//
bool ConnectFour::checkDirection(int col, int row, int deltaCol, int deltaRow, Player* player) const
{
    if (!player) {
        return false;
    }

    int count = 0;

    // Check in the positive direction
    for (int i = 0; i < 4; i++) {
        int checkCol = col + (i * deltaCol);
        int checkRow = row + (i * deltaRow);

        if (ownerAt(checkCol, checkRow) == player) {
            count++;
        } else {
            break;
        }
    }

    if (count >= 4) {
        return true;
    }

    // Check in the negative direction (but don't count the starting position twice)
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

//
// Check if there's a winner
//
Player* ConnectFour::checkForWinner()
{
    // Check all positions for a winning line
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            Player* player = ownerAt(col, row);
            if (!player) {
                continue;
            }

            // Check 4 directions: horizontal, vertical, diagonal down-right, diagonal up-right
            if (checkDirection(col, row, 1, 0, player) ||   // Horizontal
                checkDirection(col, row, 0, 1, player) ||   // Vertical
                checkDirection(col, row, 1, 1, player) ||   // Diagonal down-right
                checkDirection(col, row, 1, -1, player))    // Diagonal up-right
                return player;
        }
    }

    return nullptr;
}

//
// Check if the game is a draw (board is full)
//
bool ConnectFour::checkForDraw()
{
    // Check if all columns are full
    for (int col = 0; col < COLS; col++) {
        if (!isColumnFull(col)) {
            return false;
        }
    }
    return true;
}

//
// State string methods
//
std::string ConnectFour::initialStateString()
{
    return std::string(COLS * ROWS, '0');
}

std::string ConnectFour::stateString()
{
    std::string s(COLS * ROWS, '0');

    _grid->forEachSquare([&](ChessSquare* square, int x, int y) {
        Bit *bit = square->bit();
        if (bit) {
            int index = y * COLS + x;
            s[index] = std::to_string(bit->gameTag())[0];
        }
    });

    return s;
}

void ConnectFour::setStateString(const std::string &s)
{
    _grid->forEachSquare([&](ChessSquare* square, int x, int y) {
        int index = y * COLS + x;
        if (index < s.length()) {
            int playerNumber = s[index] - '0';
            if (playerNumber > 0) {
                Bit* bit = PieceForPlayer(playerNumber - 1);
                square->setBit(bit);
            } else {
                square->setBit(nullptr);
            }
        }
    });
}

//
// AI implementation using negamax with alpha-beta pruning
//
void ConnectFour::updateAI()
{
    // Only move once per turn
    if (_lastAIMove == getCurrentTurnNo()) {
        return;
    }
    _lastAIMove = getCurrentTurnNo();

    std::string state = stateString();
    int bestCol = -1;
    int bestScore = -999999;
    int alpha = -999999;
    int beta = 999999;
    int aiPlayerColor = 2; // AI is player 1, which uses gameTag 2

    // Try each column and evaluate
    for (int col = 0; col < COLS; col++) {
        if (!isValidMove(state, col)) {
            continue;
        }

        // Make the move
        makeMove(state, col, aiPlayerColor);

        // Evaluate this move using negamax
        int score = -negamax(state, 4, -beta, -alpha, 3 - aiPlayerColor); // opponent's color

        // Undo the move
        undoMove(state, col);

        // Update best move
        if (score > bestScore) {
            bestScore = score;
            bestCol = col;
        }

        alpha = std::max(alpha, score);
    }

    // Make the best move
    if (bestCol != -1) {
        int row = getLowestEmptyRow(bestCol);
        if (row != -1) {
            ChessSquare* square = _grid->getSquare(bestCol, row);
            if (square) {
                actionForEmptyHolder(*square);
            }
        }
    }
}

//
// AI Helper methods
//

// Check if a move is valid in the given state
bool ConnectFour::isValidMove(const std::string& state, int col) const
{
    if (col < 0 || col >= COLS) {
        return false;
    }
    // Check if top row of this column is empty
    int topIndex = 0 * COLS + col;
    return state[topIndex] == '0';
}

// Make a move in the state string
void ConnectFour::makeMove(std::string& state, int col, int playerNumber)
{
    // Find the lowest empty row in this column
    for (int row = ROWS - 1; row >= 0; row--) {
        int index = row * COLS + col;
        if (state[index] == '0') {
            state[index] = '0' + playerNumber;
            return;
        }
    }
}

// Undo a move in the state string
void ConnectFour::undoMove(std::string& state, int col)
{
    // Find the highest occupied row in this column and clear it
    for (int row = 0; row < ROWS; row++) {
        int index = row * COLS + col;
        if (state[index] != '0') {
            state[index] = '0';
            return;
        }
    }
}

// Check if there's a winner in the state string
int ConnectFour::checkWinnerInState(const std::string& state) const
{
    // Check all positions for a winning line
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            int index = row * COLS + col;
            char piece = state[index];

            if (piece == '0') continue;

            // Check 4 directions
            // Horizontal
            if (col + 3 < COLS) {
                bool win = true;
                for (int i = 0; i < 4; i++) {
                    if (state[row * COLS + col + i] != piece) {
                        win = false;
                        break;
                    }
                }
                if (win) return piece - '0';
            }

            // Vertical
            if (row + 3 < ROWS) {
                bool win = true;
                for (int i = 0; i < 4; i++) {
                    if (state[(row + i) * COLS + col] != piece) {
                        win = false;
                        break;
                    }
                }
                if (win) return piece - '0';
            }

            // Diagonal down-right
            if (row + 3 < ROWS && col + 3 < COLS) {
                bool win = true;
                for (int i = 0; i < 4; i++) {
                    if (state[(row + i) * COLS + col + i] != piece) {
                        win = false;
                        break;
                    }
                }
                if (win) return piece - '0';
            }

            // Diagonal up-right
            if (row - 3 >= 0 && col + 3 < COLS) {
                bool win = true;
                for (int i = 0; i < 4; i++) {
                    if (state[(row - i) * COLS + col + i] != piece) {
                        win = false;
                        break;
                    }
                }
                if (win) return piece - '0';
            }
        }
    }
    return 0; // No winner
}

// Evaluate board position for a player
int ConnectFour::evaluateBoard(const std::string& state, int playerColor)
{
    int score = 0;
    int opponentColor = (playerColor == 1) ? 2 : 1;

    // Check for immediate win/loss
    int winner = checkWinnerInState(state);
    if (winner == playerColor) {
        return 10000; // AI wins
    } else if (winner == opponentColor) {
        return -10000; // Opponent wins
    }

    // Score based on potential winning positions
    // Check all positions for sequences
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            // Horizontal sequences
            if (col + 3 < COLS) {
                score += scorePosition(state, col, row, 1, 0, playerColor);
            }
            // Vertical sequences
            if (row + 3 < ROWS) {
                score += scorePosition(state, col, row, 0, 1, playerColor);
            }
            // Diagonal sequences
            if (row + 3 < ROWS && col + 3 < COLS) {
                score += scorePosition(state, col, row, 1, 1, playerColor);
            }
            if (row - 3 >= 0 && col + 3 < COLS) {
                score += scorePosition(state, col, row, 1, -1, playerColor);
            }
        }
    }

    // Prefer center columns
    for (int row = 0; row < ROWS; row++) {
        int centerCol = COLS / 2;
        int index = row * COLS + centerCol;
        if (state[index] == ('0' + playerColor)) {
            score += 3;
        }
    }

    return score;
}

// Score a specific position window
int ConnectFour::scorePosition(const std::string& state, int col, int row, int deltaCol, int deltaRow, int playerColor)
{
    int myPieces = 0;
    int opponentPieces = 0;
    int empty = 0;
    int opponentColor = (playerColor == 1) ? 2 : 1;

    for (int i = 0; i < 4; i++) {
        int checkCol = col + (i * deltaCol);
        int checkRow = row + (i * deltaRow);
        int index = checkRow * COLS + checkCol;

        if (state[index] == ('0' + playerColor)) {
            myPieces++;
        } else if (state[index] == ('0' + opponentColor)) {
            opponentPieces++;
        } else {
            empty++;
        }
    }

    // If opponent has pieces, this window can't help us
    if (opponentPieces > 0 && myPieces > 0) {
        return 0;
    }

    // Score based on how many pieces we have
    if (myPieces == 3 && empty == 1) {
        return 100; // One move from winning
    } else if (myPieces == 2 && empty == 2) {
        return 10;
    } else if (myPieces == 1 && empty == 3) {
        return 1;
    }

    // Block opponent
    if (opponentPieces == 3 && empty == 1) {
        return 90; // Must block
    } else if (opponentPieces == 2 && empty == 2) {
        return 5;
    }

    return 0;
}

// Negamax with alpha-beta pruning
int ConnectFour::negamax(std::string& state, int depth, int alpha, int beta, int playerColor)
{
    // Check for terminal state
    int winner = checkWinnerInState(state);
    if (winner != 0) {
        if (winner == playerColor) {
            return 10000 - (5 - depth); // Prefer faster wins
        } else {
            return -10000 + (5 - depth); // Delay losses
        }
    }

    // Check for draw (board full)
    bool isFull = true;
    for (int col = 0; col < COLS; col++) {
        if (isValidMove(state, col)) {
            isFull = false;
            break;
        }
    }
    if (isFull) {
        return 0; // Draw
    }

    // Depth limit reached
    if (depth == 0) {
        return evaluateBoard(state, playerColor);
    }

    int maxScore = -999999;
    int opponentColor = (playerColor == 1) ? 2 : 1;

    // Try each possible move
    for (int col = 0; col < COLS; col++) {
        if (!isValidMove(state, col)) {
            continue;
        }

        makeMove(state, col, playerColor);
        int score = -negamax(state, depth - 1, -beta, -alpha, opponentColor);
        undoMove(state, col);

        maxScore = std::max(maxScore, score);
        alpha = std::max(alpha, score);

        if (alpha >= beta) {
            break; // Alpha-beta pruning
        }
    }

    return maxScore;
}
