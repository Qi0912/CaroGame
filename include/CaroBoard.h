#ifndef CAROBOARD_H
#define CAROBOARD_H

#include "Vector.h"
#include "Pair.h"
#include <cstdint>

class CaroBoard {
private:
    static const int SIZE = 15;
    char board[SIZE][SIZE];
    int row = 0, col = 0;
    int count = 0;
    std::uint64_t zobristTable[SIZE][SIZE][2];
    std::uint64_t currentHash;

    void Init_Zobrist();

public:
    CaroBoard();
    void resetBoard();

    char getCell(int row, int col) const;
    int getRow() const;
    int getCol() const;
    int getSize() const;
    int getCount() const;

    void setCell(int row, int col, char piece);
    void DrawBoard() const;
    char CheckTurn();
    void MakeMove(int row, int col);
    void UndoMove(int row, int col);

    bool CheckHorizontal(int row, int col) const;
    bool CheckVertical(int row, int col) const;
    bool CheckPrimaryDiagonal(int row, int col) const;
    bool CheckSecondaryDiagonal(int row, int col) const;
    int CheckWin(int row, int col) const;
    bool GetWinningLine(int row, int col, int& r1, int& c1, int& r2, int& c2) const;

    Vector<Pair<int, int>> GetCandidateMove() const;

    std::uint64_t GetHash() const { return this->currentHash; }
};

#endif
