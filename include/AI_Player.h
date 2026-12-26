#ifndef AI_PLAYER_H
#define AI_PLAYER_H

#include "CaroBoard.h"
#include "Pair.h"

#include <chrono>
#include <unordered_map>
#include <cstdint>

enum HashFlag { EXACT, ALPHA_BOUND, BETA_BOUND };

struct HashEntry {
    int depth;
    int score;
    HashFlag flag;
};

class AI_Player {
private:
    int maxDepth = 4;
    Pair<int, int> killerMoves[15];
    int nodeCount = 0;

    std::unordered_map<std::uint64_t, HashEntry> transpositionTable;

    std::chrono::steady_clock::time_point startTime;
    bool timeOut;
    int timeLimit_ms = 2900;

    bool CheckTimeOut();

public:
    int getMaxDepth() {
        return this->maxDepth;
    }

    void setMaxDepth(int depth) {
        this->maxDepth = depth;
    }

    int NegaMax(CaroBoard &board, int depth, int alpha, int beta,
                int color);
    Pair<int, int> FindMove(CaroBoard &board);
    Pair<int, int> OpenBook(const CaroBoard &board);
};

#endif
