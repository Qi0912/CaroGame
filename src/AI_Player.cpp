#include "AI_Player.h"
#include "CaroBoard.h"
#include "Heuristic.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>

using namespace std;

namespace {
std::atomic<std::uint64_t> publishedNodeCount{0};
std::atomic<double> publishedElapsedMilliseconds{0.0};
constexpr int MATE_SCORE = 9999999;
constexpr int SEARCH_INFINITY = 20000000;
constexpr int KILLER_MOVE_COUNT = 15;
}

void AI_ResetSearchMetrics() noexcept {
  publishedNodeCount.store(0, std::memory_order_relaxed);
  publishedElapsedMilliseconds.store(0.0, std::memory_order_relaxed);
}

std::uint64_t AI_GetCurrentNodeCount() noexcept {
  return publishedNodeCount.load(std::memory_order_relaxed);
}

double AI_GetLastElapsedMilliseconds() noexcept {
  return publishedElapsedMilliseconds.load(std::memory_order_relaxed);
}

bool AI_Player::CheckTimeOut() {
  if (this->timeOut)
    return true;
  auto now = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime).count();

  if (elapsed >= this->timeLimit_ms)
    this->timeOut = true;

  return this->timeOut;
}

int AI_Player::NegaMax(CaroBoard &board, int depth, int alpha, int beta, int color) {
  if (CheckTimeOut())
    return 0;

  this->nodeCount++;

  if ((this->nodeCount & 0xFF) == 0) {
    publishedNodeCount.store(static_cast<std::uint64_t>(this->nodeCount),
                             std::memory_order_relaxed);
  }

  int winStatus = board.CheckWin(board.getRow(), board.getCol());
  if (winStatus != 0)
    return -(MATE_SCORE + depth);

  if (depth == 0)
    return color * Heuristic::Evaluate(board);

  const std::uint64_t boardKey = board.GetHash();
  auto tableIt = transpositionTable.find(boardKey);
  if (tableIt != transpositionTable.end()) {
    const HashEntry &entry = tableIt->second;

    if (entry.depth >= depth) {
      if (entry.flag == EXACT)
        return entry.score;
      if (entry.flag == ALPHA_BOUND && entry.score <= alpha)
        return entry.score;
      if (entry.flag == BETA_BOUND && entry.score >= beta)
        return entry.score;
    }
  }

  Vector<Pair<int, int>> moves = board.GetCandidateMove();
  if (moves.empty())
    return 0;

  sort(moves.begin(), moves.end(),
       [this, &board, depth](const Pair<int, int> &a, const Pair<int, int> &b) {
         const int scoreA = Heuristic::EvaluateCell(board, a.first, a.second);
         const int scoreB = Heuristic::EvaluateCell(board, b.first, b.second);
         const bool killerA = depth < KILLER_MOVE_COUNT &&
                              a == this->killerMoves[depth];
         const bool killerB = depth < KILLER_MOVE_COUNT &&
                              b == this->killerMoves[depth];

         if (killerA != killerB)
           return killerA;
         if (scoreA != scoreB)
           return scoreA > scoreB;
         if (a.first != b.first)
           return a.first < b.first;
         return a.second < b.second;
       });

  const int originalAlpha = alpha;
  const int originalBeta = beta;
  int bestScore = -SEARCH_INFINITY;

  for (const auto &move : moves) {
    if (CheckTimeOut())
      break;

    if (board.getCell(move.first, move.second) == ' ') {
      board.MakeMove(move.first, move.second);
      const int score = -NegaMax(board, depth - 1, -beta, -alpha, -color);
      board.UndoMove(move.first, move.second);

      if (timeOut)
        break;

      if (score > bestScore)
        bestScore = score;
      if (score > alpha)
        alpha = score;
      if (alpha >= beta) {
        if (depth < KILLER_MOVE_COUNT)
          this->killerMoves[depth] = move;
        break;
      }
    }
  }

  if (timeOut)
    return 0;

  if (bestScore == -SEARCH_INFINITY)
    bestScore = 0;

  HashEntry newEntry;
  newEntry.depth = depth;
  newEntry.score = bestScore;

  if (bestScore <= originalAlpha)
    newEntry.flag = ALPHA_BOUND;
  else if (bestScore >= originalBeta)
    newEntry.flag = BETA_BOUND;
  else
    newEntry.flag = EXACT;

  if (bestScore > -MATE_SCORE && bestScore < MATE_SCORE)
    transpositionTable[boardKey] = newEntry;
  return bestScore;
}

Pair<int, int> AI_Player::OpenBook(const CaroBoard &board) {
  const int size = board.getSize();

  if (board.getCount() == 0)
    return {size / 2, size / 2};

  Vector<Pair<int, int>> moves = board.GetCandidateMove();

  if (!moves.empty()) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> dis(0, static_cast<int>(moves.size()) - 1);
    return moves[dis(gen)];
  }

  for (int row = 0; row < size; row++) {
    for (int col = 0; col < size; col++) {
      if (board.getCell(row, col) == ' ')
        return {row, col};
    }
  }

  return {-1, -1};
}

Pair<int, int> AI_Player::FindMove(CaroBoard &board) {
  const auto measurementStart = std::chrono::steady_clock::now();
  this->nodeCount = 0;
  AI_ResetSearchMetrics();
  this->timeOut = false;
  this->startTime = measurementStart;

  auto finishSearch = [&](const Pair<int, int> &move) {
    const double elapsedMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - measurementStart).count();
    publishedNodeCount.store(static_cast<std::uint64_t>(this->nodeCount),
                             std::memory_order_relaxed);
    publishedElapsedMilliseconds.store(elapsedMs, std::memory_order_relaxed);
    return move;
  };

  this->transpositionTable.clear();

  if (board.getCount() < 2) {
    Pair<int, int> openMove = OpenBook(board);
    return finishSearch(openMove);
  }

  Vector<Pair<int, int>> moves = board.GetCandidateMove();
  if (moves.empty())
    return finishSearch({-1, -1});

  sort(moves.begin(), moves.end(),
       [&board](const Pair<int, int> &a, const Pair<int, int> &b) {
         const int scoreA = Heuristic::EvaluateCell(board, a.first, a.second);
         const int scoreB = Heuristic::EvaluateCell(board, b.first, b.second);
         if (scoreA != scoreB)
           return scoreA > scoreB;
         if (a.first != b.first)
           return a.first < b.first;
         return a.second < b.second;
       });

  for (int i = 0; i < KILLER_MOVE_COUNT; i++)
    killerMoves[i] = {-1, -1};

  Pair<int, int> bestMove = moves[0];

  for (const auto &move : moves) {
    if (CheckTimeOut())
      return finishSearch(bestMove);

    board.setCell(move.first, move.second, 'O');
    const bool wins = board.CheckWin(move.first, move.second) == 2;
    board.UndoMove(move.first, move.second);
    if (wins)
      return finishSearch(move);
  }

  Pair<int, int> singleBlockingMove{-1, -1};
  int opponentWinningMoves = 0;

  for (const auto &move : moves) {
    if (CheckTimeOut())
      return finishSearch(bestMove);

    board.setCell(move.first, move.second, 'X');
    const bool blocksWin = board.CheckWin(move.first, move.second) == 1;
    board.UndoMove(move.first, move.second);

    if (blocksWin) {
      singleBlockingMove = move;
      ++opponentWinningMoves;
    }
  }

  if (opponentWinningMoves == 1)
    return finishSearch(singleBlockingMove);

  for (int currentDepth = 1; currentDepth <= this->maxDepth; currentDepth++) {
    int bestScore = -SEARCH_INFINITY;
    Pair<int, int> currentBestMove = moves[0];

    for (const auto &move : moves) {
      if (CheckTimeOut())
        break;

      board.MakeMove(move.first, move.second);
      const int score = -NegaMax(board, currentDepth - 1, -SEARCH_INFINITY,
                                 SEARCH_INFINITY, -1);
      board.UndoMove(move.first, move.second);

      if (timeOut)
        break;

      if (score > bestScore) {
        bestScore = score;
        currentBestMove = move;
      }
    }

    if (timeOut)
      break;

    bestMove = currentBestMove;

    if (bestScore >= MATE_SCORE)
      break;
  }

  return finishSearch(bestMove);
}
