#ifndef CHESS_AI_H
#define CHESS_AI_H

#include "engine.h"
#include <atomic>

struct move {
    glm::ivec2 from, to;
    int score;
};

struct undo {
    pieceOnBoard* captured = nullptr;
    glm::ivec2 capSqr;

    bool hadMoved = false;
    bool promoted = false;
    bool castled = false;

    glm::ivec2 prevEp;
    glm::ivec2 rfrom;
    glm::ivec2 rto;
};

static const int ORDER_VAL[] = {1, 3, 3, 5, 9, 0};

//ai the player can play against
class bot {
public:
    bot(engine* real);
    ~bot();

    void snapshot();
    move findMove(int maxDepth, int maxMs);

    std::vector<move> genMoves(side s, bool capturesOnly = false);
    undo makeMove(move m);
    void undoMove(move m, undo u);
    int negamax(int depth, int alpha, int beta, side s);
    int quiesce(int alpha, int beta, side s);
    bool shouldStop();

    std::chrono::steady_clock::time_point deadline;
    bool stopped = false;
    unsigned nodes = 0;
private:
    engine* real;
    engine sim;
    engine* e;
    void clearSim();
};


#endif //CHESS_AI_H