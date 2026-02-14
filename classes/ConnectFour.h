#pragma once
#include "Game.h"

//
// Connect Four - the classic vertical four-in-a-row game
//

class ConnectFour : public Game
{
public:
    ConnectFour();
    ~ConnectFour();

    // Required Game interface methods
    void        setUpBoard() override;
    Player*     checkForWinner() override;
    bool        checkForDraw() override;
    std::string initialStateString() override;
    std::string stateString() override;
    void        setStateString(const std::string &s) override;
    bool        actionForEmptyHolder(BitHolder &holder) override;
    bool        canBitMoveFrom(Bit &bit, BitHolder &src) override;
    bool        canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst) override;
    void        stopGame() override;

    // AI methods
    void        updateAI() override;
    bool        gameHasAI() override { return true; }
    Grid*       getGrid() override { return _grid; }

private:
    // Board dimensions
    static const int COLS = 7;
    static const int ROWS = 6;

    // Helper methods
    Bit*        PieceForPlayer(const int playerNumber);
    Player*     ownerAt(int col, int row) const;
    int         getLowestEmptyRow(int col) const;
    bool        isColumnFull(int col) const;
    bool        checkDirection(int col, int row, int deltaCol, int deltaRow, Player* player) const;

    // AI methods
    int         evaluateBoard(const std::string& state, int playerColor);
    int         negamax(std::string& state, int depth, int alpha, int beta, int playerColor);
    int         scorePosition(const std::string& state, int col, int row, int deltaCol, int deltaRow, int playerColor);
    bool        isValidMove(const std::string& state, int col) const;
    void        makeMove(std::string& state, int col, int playerNumber);
    void        undoMove(std::string& state, int col);
    int         checkWinnerInState(const std::string& state) const;

    Grid*       _grid;
    unsigned int _lastAIMove;
};
