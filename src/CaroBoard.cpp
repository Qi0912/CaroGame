#include "CaroBoard.h"
#include <iostream>
#include <random>

using namespace std;

const int CaroBoard::SIZE;


void CaroBoard::Init_Zobrist() {
  mt19937_64 rng(123456789);
  uniform_int_distribution<uint64_t> dist;

  for (int i = 0; i < SIZE; i++) {
    for (int j = 0; j < SIZE; j++) {
      zobristTable[i][j][0] = dist(rng);
      zobristTable[i][j][1] = dist(rng);
    }
  }

  currentHash = 0;
}

CaroBoard::CaroBoard() {
  resetBoard();
}

void CaroBoard::resetBoard() {
  for (int i = 0; i < SIZE; i++) {
    for (int j = 0; j < SIZE; j++) {
      board[i][j] = ' ';
    }
  }
  count = 0;
  row = 0;
  col = 0;
  Init_Zobrist();
}

char CaroBoard::getCell(int row, int col) const {
  if (row < 0 || row >= SIZE || col < 0 || col >= SIZE) return ' ';
  return this->board[row][col];
}

void CaroBoard::setCell(int row, int col, char piece) {
  if (row < 0 || row >= SIZE || col < 0 || col >= SIZE) return;

  char oldPiece = this->board[row][col];
  if (oldPiece == piece) return;

  if (oldPiece == 'X') {
    this->currentHash ^= zobristTable[row][col][0];
    --count;
  } else if (oldPiece == 'O') {
    this->currentHash ^= zobristTable[row][col][1];
    --count;
  }

  this->board[row][col] = piece;
  this->row = row;
  this->col = col;

  if (piece == 'X') {
    this->currentHash ^= zobristTable[row][col][0];
    ++count;
  } else if (piece == 'O') {
    this->currentHash ^= zobristTable[row][col][1];
    ++count;
  }
}

int CaroBoard::getRow() const { return this->row; }

int CaroBoard::getCol() const { return this->col; }

int CaroBoard::getSize() const { return this->SIZE; }

int CaroBoard::getCount() const { return count; }

void CaroBoard::DrawBoard() const {
  cout << "     0   1   2   3   4   5   6   7   8   9   10  11  12  13  14"
       << endl;
  cout << "   -------------------------------------------------------------"
       << endl;
  for (int i = 0; i < SIZE; i++) {
    if (i < 10)
      cout << i << "  ";
    else
      cout << i << " ";

    for (int j = 0; j < SIZE; j++) {
      if (j != 0)
        cout << " " << board[i][j] << " |";
      else
        cout << "| " << board[i][j] << " |";
    }
    cout << endl
         << "   -------------------------------------------------------------"
         << endl;
  }
}

char CaroBoard::CheckTurn() {
  if (count % 2 == 0)
    return 'X';
  return 'O';
}

void CaroBoard::MakeMove(int row, int col) {
  if (row < 0 || row >= SIZE || col < 0 || col >= SIZE || board[row][col] != ' ') {
    return;
  }

  this->row = row;
  this->col = col;
  char piece = CheckTurn();
  this->board[row][col] = piece;

  int pieceIndex = (piece == 'X') ? 0 : 1;
  this->currentHash ^= zobristTable[row][col][pieceIndex];

  ++count;
}

void CaroBoard::UndoMove(int row, int col) {
  if (row < 0 || row >= SIZE || col < 0 || col >= SIZE) return;

  char piece = this->board[row][col];
  if (piece == ' ') return;

  this->board[row][col] = ' ';
  int pieceIndex = (piece == 'X') ? 0 : 1;
  this->currentHash ^= zobristTable[row][col][pieceIndex];

  --count;
}

bool CaroBoard::CheckHorizontal(int row, int col) const {
  int countLeft = 0, countRight = 0;
  char a = this->board[row][col];

  for (int i = col; i < SIZE; i++) {
    if (this->board[row][i] == a)
      countRight++;
    else
      break;
  }

  for (int i = col - 1; i >= 0; i--) {
    if (this->board[row][i] == a)
      countLeft++;
    else
      break;
  }

  return countLeft + countRight >= 5;
}

bool CaroBoard::CheckVertical(int row, int col) const {
  int countUp = 0, countDown = 0;
  char a = this->board[row][col];

  for (int i = row; i >= 0; i--) {
    if (this->board[i][col] == a)
      countUp++;
    else
      break;
  }

  for (int i = row + 1; i < SIZE; i++) {
    if (this->board[i][col] == a)
      countDown++;
    else
      break;
  }

  return countUp + countDown >= 5;
}

bool CaroBoard::CheckPrimaryDiagonal(int row, int col) const {
  int countUp = 0, countDown = 0;
  char a = this->board[row][col];

  for (int i = 0; i < SIZE; i++) {
    if (row - i < 0 || col - i < 0)
      break;
    if (this->board[row - i][col - i] == a)
      countUp++;
    else
      break;
  }

  for (int i = 1; i < SIZE; i++) {
    if (row + i >= SIZE || col + i >= SIZE)
      break;
    if (this->board[row + i][col + i] == a)
      countDown++;
    else
      break;
  }

  return countUp + countDown >= 5;
}

bool CaroBoard::CheckSecondaryDiagonal(int row, int col) const {
  int countUp = 0, countDown = 0;
  char a = this->board[row][col];

  for (int i = 0; i < SIZE; i++) {
    if (row - i < 0 || col + i >= SIZE)
      break;
    if (this->board[row - i][col + i] == a)
      countUp++;
    else
      break;
  }

  for (int i = 1; i < SIZE; i++) {
    if (row + i >= SIZE || col - i < 0)
      break;
    if (this->board[row + i][col - i] == a)
      countDown++;
    else
      break;
  }

  return countUp + countDown >= 5;
}

int CaroBoard::CheckWin(int row, int col) const {
  if (row < 0 || row >= SIZE || col < 0 || col >= SIZE) return 0;
  char a = this->board[row][col];
  if (a != 'X' && a != 'O') return 0;

  if (CheckHorizontal(row, col) || CheckVertical(row, col) ||
      CheckPrimaryDiagonal(row, col) || CheckSecondaryDiagonal(row, col)) {
    if (a == 'X')
      return 1;
    else
      return 2;
  }

  return 0;
}

bool CaroBoard::GetWinningLine(int row, int col, int& r1, int& c1, int& r2, int& c2) const {
  if (row < 0 || row >= SIZE || col < 0 || col >= SIZE) return false;
  char a = this->board[row][col];
  if (a != 'X' && a != 'O') return false;

  // 1. Horizontal
  {
    int left = col;
    while (left - 1 >= 0 && this->board[row][left - 1] == a) left--;
    int right = col;
    while (right + 1 < SIZE && this->board[row][right + 1] == a) right++;
    if (right - left + 1 >= 5) {
      r1 = row; c1 = left;
      r2 = row; c2 = right;
      return true;
    }
  }

  // 2. Vertical
  {
    int up = row;
    while (up - 1 >= 0 && this->board[up - 1][col] == a) up--;
    int down = row;
    while (down + 1 < SIZE && this->board[down + 1][col] == a) down++;
    if (down - up + 1 >= 5) {
      r1 = up; c1 = col;
      r2 = down; c2 = col;
      return true;
    }
  }

  // 3. Primary Diagonal (\)
  {
    int d1 = 0;
    while (row - (d1 + 1) >= 0 && col - (d1 + 1) >= 0 &&
           this->board[row - (d1 + 1)][col - (d1 + 1)] == a) d1++;
    int d2 = 0;
    while (row + (d2 + 1) < SIZE && col + (d2 + 1) < SIZE &&
           this->board[row + (d2 + 1)][col + (d2 + 1)] == a) d2++;
    if (d1 + d2 + 1 >= 5) {
      r1 = row - d1; c1 = col - d1;
      r2 = row + d2; c2 = col + d2;
      return true;
    }
  }

  // 4. Secondary Diagonal (/)
  {
    int d1 = 0;
    while (row - (d1 + 1) >= 0 && col + (d1 + 1) < SIZE &&
           this->board[row - (d1 + 1)][col + (d1 + 1)] == a) d1++;
    int d2 = 0;
    while (row + (d2 + 1) < SIZE && col - (d2 + 1) >= 0 &&
           this->board[row + (d2 + 1)][col - (d2 + 1)] == a) d2++;
    if (d1 + d2 + 1 >= 5) {
      r1 = row - d1; c1 = col + d1;
      r2 = row + d2; c2 = col - d2;
      return true;
    }
  }

  return false;
}

vector<pair<int, int>> CaroBoard::GetCandidateMove() const {
  vector<pair<int, int>> listMove;

  for (int i = 0; i < this->SIZE; i++) {
    for (int j = 0; j < this->SIZE; j++) {
      int cnt = 0;
      pair<int, int> move;

      if (this->board[i][j] == ' ') {
        if (i - 1 >= 0 && this->board[i - 1][j] != ' ')
          cnt++;
        if (i - 1 >= 0 && j - 1 >= 0 && this->board[i - 1][j - 1] != ' ')
          cnt++;
        if (i - 1 >= 0 && j + 1 < this->SIZE &&
            this->board[i - 1][j + 1] != ' ')
          cnt++;
        if (i + 1 < this->SIZE && this->board[i + 1][j] != ' ')
          cnt++;
        if (i + 1 < this->SIZE && j - 1 >= 0 &&
            this->board[i + 1][j - 1] != ' ')
          cnt++;
        if (i + 1 < this->SIZE && j + 1 < this->SIZE &&
            this->board[i + 1][j + 1] != ' ')
          cnt++;
        if (j - 1 >= 0 && this->board[i][j - 1] != ' ')
          cnt++;
        if (j + 1 < this->SIZE && this->board[i][j + 1] != ' ')
          cnt++;
      } else
        continue;

      if (cnt != 0) {
        move.first = i;
        move.second = j;
        listMove.push_back(move);
      }
    }
  }

  return listMove;
}