#ifndef HEURISTIC_H
#define HEURISTIC_H
#include "CaroBoard.h"

class Heuristic {
private:
  static constexpr int WIN_SCORE = 9999999;
  static constexpr int OPEN_FOUR_SCORE = 100000;
  static constexpr int OPEN_THREE_SCORE = 50000;
  static constexpr int BLOCKED_FOUR_SCORE = 10000;
  static constexpr int BLOCKED_THREE_SCORE = 1000;
  static constexpr int OPEN_TWO_SCORE = 500;
  static constexpr int BLOCKED_TWO_SCORE = 50;

public:
  static int EvaluateLine(const CaroBoard &board, int row, int col, int mode);
  static int Evaluate(const CaroBoard &board);
  static int EvaluateCell(CaroBoard &board, int row, int col);
};

#endif
