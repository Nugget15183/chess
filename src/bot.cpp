#include "bot.h"

#include <random>

//creates a list of all possible moves the bot can make
std::vector<move> bot::genMoves(side s, bool capturesOnly) {
    std::vector<move> moves;

    for (int x=0; x<8; x++) {
        for (int y=0; y<8; y++) {
            pieceOnBoard* p = e->board[x][y];
            if (!p || p->color != s) continue;

            for (int tx = 0; tx < 8; tx++) {
                for (int ty = 0; ty < 8; ty++) {
                    if (tx == x && ty == y) continue;

                    pieceOnBoard* tgt = e->board[tx][ty];
                    bool maybeEp = p->type == PAWN && tx != x && !tgt;

                    if (capturesOnly && !tgt && !maybeEp) continue;
                    if (!e->isLegal({tx, ty}, {x, y}, *p)) continue;

                    int sc = 0;
                    if (tgt) {
                        sc = 10000 + 10 * ORDER_VAL[tgt->type] - ORDER_VAL[p->type];
                    } else if (maybeEp) {
                        sc = 10000 + 10 * ORDER_VAL[PAWN] - ORDER_VAL[PAWN];
                    }

                    if (p->type == PAWN && (ty == 0 || ty == 7)) {
                        sc += 9000;
                    }

                    moves.push_back({{x, y}, {tx, ty}, sc});
                }
            }
        }
    }

    std::stable_sort(moves.begin(), moves.end(), [](const move& a, const move& b) -> bool {
        return a.score > b.score;
    });

    return moves;
}

int bot::quiesce(int alpha, int beta, side s) {
    if (shouldStop()) return 0;

    int stand = (s == WHITE ? 1 : -1) * e->evaluate();
    if (stand >= beta) return stand;
    if (stand > alpha) alpha = stand;

    side opp = s == WHITE ? BLACK : WHITE;
    for (const move& m : genMoves(s, true)) {
        undo u = makeMove(m);

        int score = -quiesce(-beta, -alpha, opp);

        undoMove(m,u);

        if (stopped) return 0;
        if (score >= beta) return score;
        if (score > alpha) alpha = score;
    }

    return alpha;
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
    if (p->type == PAWN && (m.to.y == 7 || m.to.y == 0)) {
        p->type = QUEEN;
        u.promoted = true;
    }

    if (p->type == KING && abs(m.to.x - m.from.x) == 2) {
        int dir = (m.to.x > m.from.x) ? 1 : -1;
        u.castled = true;
        u.rfrom = {dir > 0 ? 7 : 0, m.from.y};
        u.rto   = {m.from.x + dir, m.from.y};

        pieceOnBoard* rook = e->board[u.rfrom.x][u.rfrom.y];
        e->board[u.rto.x][u.rto.y] = rook;
        e->board[u.rfrom.x][u.rfrom.y] = nullptr;
        rook->hasMoved = true;
    }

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

    if (u.castled) {
        pieceOnBoard* rook = e->board[u.rto.x][u.rto.y];
        e->board[u.rfrom.x][u.rfrom.y] = rook;
        e->board[u.rto.x][u.rto.y] = nullptr;
        rook->hasMoved = false;
    }

    p->hasMoved = u.hadMoved;
    e->epSquare = u.prevEp;

    if (u.promoted) p->type = PAWN;
}

int bot::negamax(int depth, int alpha, int beta, side s) {
    if (shouldStop()) return 0;
    if (depth <= 0) return quiesce(alpha, beta, s);

    std::vector<move> moves = genMoves(s);
    if (moves.empty()) return e->inCheck(s) ? -(100000 + depth) : 0;

    side opp = s == WHITE ? BLACK : WHITE;
    int best = -1000000;

    for (const move& m : moves) {
        undo u = makeMove(m);
        int score = -negamax(depth - 1, -beta, -alpha, opp);
        undoMove(m, u);

        if (stopped) return 0;
        if (score > best) best = score;
        if (best > alpha) alpha = best;
        if (alpha >= beta) break;
    }
    return best;
}

move bot::findMove(int maxDepth, int maxMs) {
    side me = e->playsAs == WHITE ? BLACK : WHITE;

    stopped = false;
    nodes = 0;
    deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(maxMs);

    std::vector<move> moves = genMoves(me);

    static std::mt19937 rng{std::random_device{}()};
    std::shuffle(moves.begin(), moves.end(), rng);

    std::stable_sort(moves.begin(), moves.end(), [](const move& a, const move& b) {
        return a.score > b.score;
    });

    move bestMove = moves[0];

    for (int depth=1; depth <= maxDepth; depth++) {
        int best = -1000000, alpha = -1000000;
        move iterBest = moves[0];

        for (const move& m : moves) {
            undo u = makeMove(m);
            int score = -negamax(depth - 1, -1000000, -alpha, e->playsAs);
            undoMove(m, u);

            if (stopped)break;
            if (score > best) { best = score; iterBest = m; }
            if (best > alpha) alpha = best;
        }

        if (stopped)break;
        bestMove = iterBest;

        auto it = std::find_if(moves.begin(), moves.end(), [&](const move& m) {
            return m.from == bestMove.from && m.to == bestMove.to;
        });

        std::rotate(moves.begin(), it, it + 1);

        //found forced mate
        if (best >= 90000) break;
    }

    return bestMove;
}

void bot::clearSim() {
    for (auto &col : sim.board) {
        for (auto &p : col) {
            delete p;
            p = nullptr;
        }
    }
}

void bot::snapshot() {
    clearSim();
    sim.board.assign(8, std::vector<pieceOnBoard*>(8, nullptr));
    for (int x=0; x<8; x++) {
        for (int y=0; y<8; y++) {
            if (real->board[x][y] != nullptr) {
                sim.board[x][y] = new pieceOnBoard(*real->board[x][y]);
            }
        }
    }

    sim.epSquare = real->epSquare;
    sim.playsAs = real->playsAs;
    sim.turn = real->turn;
}

bool bot::shouldStop() {
    if (stopped) return true;
    if (real->cancel.load(std::memory_order_relaxed)){ stopped = true; return true;}
    if ((++nodes & 1023) == 0 && std::chrono::steady_clock::now() >= deadline) stopped = true;
    return stopped;
}

bot::bot(engine *real) : real(real) { e = &sim; }

bot::~bot() {
    clearSim();
}
