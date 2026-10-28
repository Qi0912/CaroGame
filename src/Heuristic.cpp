#include "Heuristic.h"
#include "CaroBoard.h"

int Heuristic::EvaluateLine(const CaroBoard &board, int row, int col,
                            int mode) {
  int countLine = 0, isBlock = 0;
  char player = board.getCell(row, col);
  char competitor = (player == 'X') ? 'O' : 'X';
  int sz = board.getSize();

  if (mode == 1) {
    if (col - 1 < 0 || board.getCell(row, col - 1) == competitor)
      isBlock++;
    while (col < sz && board.getCell(row, col) == player) {
      countLine++;
      col++;
    }
    if (col >= sz || board.getCell(row, col) == competitor)
      isBlock++;
  } else if (mode == 2) {
    if (row - 1 < 0 || board.getCell(row - 1, col) == competitor)
      isBlock++;
    while (row < sz && board.getCell(row, col) == player) {
      countLine++;
      row++;
    }
    if (row >= sz || board.getCell(row, col) == competitor)
      isBlock++;
  } else if (mode == 3) {
    if (col - 1 < 0 || row - 1 < 0 ||
        board.getCell(row - 1, col - 1) == competitor)
      isBlock++;
    while (row < sz && col < sz && board.getCell(row, col) == player) {
      countLine++;
      col++;
      row++;
    }
    if (col >= sz || row >= sz || board.getCell(row, col) == competitor)
      isBlock++;
  } else if (mode == 4) {
    if (col + 1 >= sz || row - 1 < 0 ||
        board.getCell(row - 1, col + 1) == competitor)
      isBlock++;
    while (row < sz && col >= 0 && board.getCell(row, col) == player) {
      countLine++;
      col--;
      row++;
    }
    if (col < 0 || row >= sz || board.getCell(row, col) == competitor)
      isBlock++;
  }

  if (isBlock == 2 && countLine < 5)
    return 0;
  if (countLine >= 5)
    return WIN_SCORE;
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
  int totalScore = 0;
  int sz = board.getSize();

  for (int i = 0; i < sz; i++) {
    for (int j = 0; j < sz; j++) {
      char piece = board.getCell(i, j);
      if (piece == ' ')
        continue;

      int cellScore = 0;
      cellScore += EvaluateLine(board, i, j, 1);
      cellScore += EvaluateLine(board, i, j, 2);
      cellScore += EvaluateLine(board, i, j, 3);
      cellScore += EvaluateLine(board, i, j, 4);

      if (piece == 'O')
        totalScore += cellScore;
      else if (piece == 'X')
        totalScore -= (int)(cellScore * 1.5);
    }
  }

  return totalScore;
}

int Heuristic::EvaluateCell(CaroBoard &board, int row, int col) {
  int score = 0;



  board.setCell(row, col, 'O');
  score += EvaluateLine(board, row, col, 1) + EvaluateLine(board, row, col, 2) +
           EvaluateLine(board, row, col, 3) + EvaluateLine(board, row, col, 4);

  board.setCell(row, col, 'X');
  score += EvaluateLine(board, row, col, 1) + EvaluateLine(board, row, col, 2) +
           EvaluateLine(board, row, col, 3) + EvaluateLine(board, row, col, 4);

  board.setCell(row, col, ' ');

  return score;
}