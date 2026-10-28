#include "AI_Player.h"
#include "CaroBoard.h"
#include "Heuristic.h"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <random>
#include <utility>

using namespace std;

bool AI_Player::CheckTimeOut() {
  if (this->timeOut)
    return true;
  auto now = steady_clock::now();
  auto elapsed = duration_cast<milliseconds>(now - startTime).count();

  if (elapsed >= this->timeLimit_ms) {
    this->timeOut = true;
  }
  return this->timeOut;
}

int AI_Player::NegaMax(CaroBoard &board, int depth, int alpha, int beta,
                       int color) {
  if (CheckTimeOut())
    return 0;

  this->nodeCount++;

  int winStatus = board.CheckWin(board.getRow(), board.getCol());
  if (winStatus != 0) {
    return -(999999 + depth);
  }
  if (depth == 0) {
    return color * Heuristic::Evaluate(board);
  }

  uint64_t boardKey = board.GetHash();

  if (transpositionTable.find(boardKey) != transpositionTable.end()) {
    const HashEntry &entry = transpositionTable[boardKey];

    if (entry.depth >= depth) {
      if (entry.flag == EXACT) {
        return entry.score;
      } else if (entry.flag == ALPHA_BOUND && entry.score <= alpha) {
        return alpha;
      } else if (entry.flag == BETA_BOUND && entry.score >= beta) {
        return beta;
      }
    }
  }

  vector<pair<int, int>> moves = board.GetCandidateMove();

  sort(moves.begin(), moves.end(),
       [this, &board, depth](const pair<int, int> &a, const pair<int, int> &b) {
         int scoreA = Heuristic::EvaluateCell(board, a.first, a.second);
         int scoreB = Heuristic::EvaluateCell(board, b.first, b.second);

         if (a == this->killerMoves[depth]) {
           scoreA += 500000;
         } else if (b == this->killerMoves[depth]) {
           scoreB += 500000;
         }

         return scoreA > scoreB;
       });

  int originalAlpha = alpha;
  int bestScore = -99999999;

  for (const auto &move : moves) {
    if (timeOut)
      break;

    if (board.getCell(move.first, move.second) == ' ') {
      board.MakeMove(move.first, move.second);
      int score = -NegaMax(board, depth - 1, -beta, -alpha, -color);
      board.UndoMove(move.first, move.second);

      if (score > bestScore) {
        bestScore = score;
      }
      if (score > alpha) {
        alpha = score;
      }
      if (alpha >= beta) {
        this->killerMoves[depth] = move;
        break;
      }
    }
  }

  if (!timeOut) {
    HashEntry newEntry;
    newEntry.depth = depth;
    newEntry.score = bestScore;

    if (bestScore <= originalAlpha) {
      newEntry.flag = ALPHA_BOUND;
    } else if (bestScore >= beta) {
      newEntry.flag = BETA_BOUND;
    } else {
      newEntry.flag = EXACT;
    }

    transpositionTable[boardKey] = newEntry;
  }

  return bestScore;
}

pair<int, int> AI_Player::OpenBook(const CaroBoard &board) {
  int size = board.getSize();

  pair<int, int> xRowCol = {board.getRow(), board.getCol()};
  pair<int, int> openMove = {0, 0};

  random_device rd;
  mt19937 gen(rd());
  uniform_int_distribution<int> dis(1, 8);

  int randomNum = dis(gen);

  switch (randomNum) {
  case 1: {
    int x = xRowCol.first - 1;
    int y = xRowCol.second - 1;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 2: {
    int x = xRowCol.first - 1;
    int y = xRowCol.second;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 3: {
    int x = xRowCol.first - 1;
    int y = xRowCol.second + 1;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 4: {
    int x = xRowCol.first;
    int y = xRowCol.second + 1;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 5: {
    int x = xRowCol.first + 1;
    int y = xRowCol.second + 1;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 6: {
    int x = xRowCol.first + 1;
    int y = xRowCol.second;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 7: {
    int x = xRowCol.first + 1;
    int y = xRowCol.second - 1;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  case 8: {
    int x = xRowCol.first;
    int y = xRowCol.second - 1;
    openMove = {x, y};
    if (x >= 0 && x < size && y >= 0 && y < size)
      return openMove;
    else
      break;
  }
  }

  return {-1, -1};
}

pair<int, int> AI_Player::FindMove(CaroBoard &board) {

  this->transpositionTable.clear();

  if (board.getCount() < 2) {
    pair<int, int> openMove = OpenBook(board);
    return openMove;
  }

  vector<pair<int, int>> moves = board.GetCandidateMove();

  sort(moves.begin(), moves.end(),
       [&board](const pair<int, int> &a, const pair<int, int> &b) {
         return Heuristic::EvaluateCell(board, a.first, a.second) >
                Heuristic::EvaluateCell(board, b.first, b.second);
       });

  startTime = steady_clock::now();
  timeOut = false;

  for (int i = 0; i < 15; i++) {
    killerMoves[i] = {-1, -1};
  }

  pair<int, int> bestMove = moves[0];

  for (const auto &move : moves) {
    board.setCell(move.first, move.second, 'O');
    if (board.CheckWin(move.first, move.second) == 2) {
      board.UndoMove(move.first, move.second);
      return move;
    }
    board.UndoMove(move.first, move.second);
  }

  for (const auto &move : moves) {
    board.setCell(move.first, move.second, 'X');
    if (board.CheckWin(move.first, move.second) == 1) {
      board.UndoMove(move.first, move.second);
      return move;
    }
    board.UndoMove(move.first, move.second);
  }

  this->nodeCount = 0;

  for (int currentDepth = 1; currentDepth <= this->maxDepth; currentDepth++) {

    int bestScore = -9999999;
    pair<int, int> currentBestMove = moves[0];

    for (const auto &move : moves) {
      board.MakeMove(move.first, move.second);
      int x = -NegaMax(board, currentDepth - 1, -99999999, 99999999, -1);
      board.UndoMove(move.first, move.second);

      if (timeOut)
        break;


      if (x > bestScore) {
        bestScore = x;
        currentBestMove = move;
      }
    }

    if (timeOut)
      break;

    bestMove = currentBestMove;

    if (bestScore > 999999)
      break;
  }

  return bestMove;
}
