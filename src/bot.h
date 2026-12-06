#ifndef CHESS_AI_H
#define CHESS_AI_H

#include "engine.h"

struct move {
    glm::ivec2 from, to;
};

struct undo {
    pieceOnBoard* captured = nullptr;
    glm::ivec2 capSqr;

    bool hadMoved = false;

    glm::ivec2 prevEp;

    bool castled = false;
    glm::ivec2 rfrom;
    glm::ivec2 rto;
};


//ai the player can play against
class bot {
public:
    explicit bot(engine* e) {
        this->e = e;
    }

    std::vector<move> genMoves(side s);
    undo makeMove(move m);
    void undoMove(move m, undo u);
    int negamax(int depth, int alpha, int beta, side s);
    void botMove(int depth=3);

    engine* e;
};


#endif //CHESS_AI_H