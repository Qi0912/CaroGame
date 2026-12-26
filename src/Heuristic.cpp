#include "Heuristic.h"
#include "CaroBoard.h"

#include <algorithm>

int Heuristic::EvaluateLine(const CaroBoard &board, int row, int col,
                            int mode) {
  if (row < 0 || row >= board.getSize() || col < 0 || col >= board.getSize())
    return 0;

  char player = board.getCell(row, col);
  if (player != 'X' && player != 'O')
    return 0;

  int dr = 0;
  int dc = 0;

  switch (mode) {
  case 1:
    dc = 1;
    break;
  case 2:
    dr = 1;
    break;
  case 3:
    dr = 1;
    dc = 1;
    break;
  case 4:
    dr = 1;
    dc = -1;
    break;
  default:
    return 0;
  }

  const int size = board.getSize();
  int countLine = 1;
  int isBlock = 0;

  int r = row - dr;
  int c = col - dc;
  while (r >= 0 && r < size && c >= 0 && c < size &&
         board.getCell(r, c) == player) {
    ++countLine;
    r -= dr;
    c -= dc;
  }
  if (r < 0 || r >= size || c < 0 || c >= size ||
      board.getCell(r, c) != ' ')
    ++isBlock;

  r = row + dr;
  c = col + dc;
  while (r >= 0 && r < size && c >= 0 && c < size &&
         board.getCell(r, c) == player) {
    ++countLine;
    r += dr;
    c += dc;
  }
  if (r < 0 || r >= size || c < 0 || c >= size ||
      board.getCell(r, c) != ' ')
    ++isBlock;

  if (countLine >= 5)
    return WIN_SCORE;
  if (isBlock == 2)
    return 0;
  if (countLine == 4 && isBlock == 0)
    return OPEN_FOUR_SCORE;
  if (countLine == 4 && isBlock == 1)
    return BLOCKED_FOUR_SCORE;
  if (countLine == 3 && isBlock == 0)
    return OPEN_THREE_SCORE;
  if (countLine == 3 && isBlock == 1)
    return BLOCKED_THREE_SCORE;
  if (countLine == 2 && isBlock == 0)
    return OPEN_TWO_SCORE;
  if (countLine == 2 && isBlock == 1)
    return BLOCKED_TWO_SCORE;
  return 0;
}

int Heuristic::Evaluate(const CaroBoard &board) {
  const int size = board.getSize();
  const int directions[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
  long long totalScore = 0;

  for (int row = 0; row < size; ++row) {
    for (int col = 0; col < size; ++col) {
      const char piece = board.getCell(row, col);
      if (piece != 'X' && piece != 'O')
        continue;

      for (int mode = 1; mode <= 4; ++mode) {
        const int dr = directions[mode - 1][0];
        const int dc = directions[mode - 1][1];
        const int previousRow = row - dr;
        const int previousCol = col - dc;

        if (previousRow >= 0 && previousRow < size && previousCol >= 0 &&
            previousCol < size &&
            board.getCell(previousRow, previousCol) == piece)
          continue;

        const int lineScore = EvaluateLine(board, row, col, mode);
        if (piece == 'O')
          totalScore += lineScore;
        else
          totalScore -= static_cast<int>(lineScore * 1.5);
      }
    }
  }

  const long long scoreLimit = static_cast<long long>(WIN_SCORE) - 1;
  totalScore = std::max(-scoreLimit, std::min(scoreLimit, totalScore));
  return static_cast<int>(totalScore);
}

int Heuristic::EvaluateCell(CaroBoard &board, int row, int col) {
  if (row < 0 || row >= board.getSize() || col < 0 || col >= board.getSize() ||
      board.getCell(row, col) != ' ')
    return 0;

  CaroBoard testBoard = board;
  int scoreO = 0;
  int scoreX = 0;

  testBoard.setCell(row, col, 'O');
  for (int mode = 1; mode <= 4; ++mode)
    scoreO += EvaluateLine(testBoard, row, col, mode);

  testBoard.setCell(row, col, 'X');
  for (int mode = 1; mode <= 4; ++mode)
    scoreX += EvaluateLine(testBoard, row, col, mode);

  const long long score = static_cast<long long>(scoreO) +
                          static_cast<long long>(scoreX * 1.5);
  const long long scoreLimit = static_cast<long long>(WIN_SCORE) - 1;
  return static_cast<int>(std::max(-scoreLimit, std::min(scoreLimit, score)));
}
