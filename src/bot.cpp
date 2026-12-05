#include "bot.h"

#include <random>

//creates a list of all possible moves the bot can make
std::vector<move> bot::genMoves(side s) {
    std::vector<move> moves;

    for (int x=0; x<8; x++) {
        for (int y=0; y<8; y++) {
            pieceOnBoard* p = e->board[x][y];
            if (!p || p->color != s) continue;

            for (int tx = 0; tx < 8; tx++) {
                for (int ty = 0; ty < 8; ty++) {
                    if (tx == x && ty == y) continue;
                    if (e->isSqareValid({tx, ty}, {x, y}, *p)) {
                        moves.push_back({{x, y}, {tx, ty}});
                    }
                }
            }
        }
    }

    return moves;
}

undo bot::makeMove(move m) {
    pieceOnBoard* p = e->board[m.from.x][m.from.y];
    undo u;
    u.hadMoved = p->hasMoved;
    u.prevEp = e->epSquare;
    u.capSqr = m.to;

    if (p->type == PAWN && m.from.x != m.to.x && e->board[m.to.x][m.to.y] == nullptr) {
        u.capSqr = glm::ivec2(m.to.x, m.from.y);
    }

    u.captured = e->board[u.capSqr.x][u.capSqr.y];
    e->board[u.capSqr.x][u.capSqr.y] = nullptr;

    e->board[m.to.x][m.to.y] = p;
    e->board[m.from.x][m.from.y] = nullptr;
    p->hasMoved = true;

    if (p->type == PAWN && abs(m.to.y - m.from.y) == 2) {
        e->epSquare = glm::ivec2(m.from.x, (m.from.y + m.to.y) / 2);
    } else {
        e->epSquare = glm::ivec2(-1);
    }

    return u;
}

void bot::undoMove(move m, undo u) {
    pieceOnBoard *p = e->board[m.to.x][m.to.y];

    e->board[m.from.x][m.from.y] = p;
    e->board[m.to.x][m.to.y] = nullptr;
    e->board[u.capSqr.x][u.capSqr.y] = u.captured;

    p->hasMoved = u.hadMoved;
    e->epSquare = u.prevEp;
}

int bot::negamax(int depth, int alpha, int beta, side s) {
    if (depth == 0) return (s == WHITE ? 1 : -1) * e->evaluate();

    side opp = s == WHITE ? BLACK : WHITE;
    int best = -1000000;

    for (const move& m : genMoves(s)) {
        undo u = makeMove(m);

        int score;
        if (u.captured && u.captured->type == KING) {
            score = 100000;
        } else {
            score = -negamax(depth - 1, -beta, -alpha, opp);
        }

        undoMove(m, u);

        if (score > best) best = score;
        if (best > alpha) alpha = best;
        if (alpha >= beta) break;
    }

    return best;
}

void bot::botMove(int depth) {
    side me = e->playsAs == WHITE ? BLACK : WHITE;

    std::vector<move> moves = genMoves(me);
    if (moves.empty()) return;

    static std::mt19937 rng{std::random_device{}()};
    std::shuffle(moves.begin(), moves.end(), rng);

    move bestMove = moves[0];
    int best = -1000000, alpha = -1000000;

    for (const move& m : moves) {
        undo u = makeMove(m);

        int score;
        if (u.captured && u.captured->type == KING) {
            score = 100000 + depth;
        } else {
            score = -negamax(depth - 1, -1000000, -alpha, e->playsAs);
        }

        undoMove(m, u);

        if (score > best) {best = score; bestMove = m;}
        if (best > alpha) alpha = best;
    }

    undo u = makeMove(bestMove);
    delete u.captured;
    e->turn = e->playsAs;
}