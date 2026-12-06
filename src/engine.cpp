#include "engine.h"

#include <random>

#include "bot.h"
#include "bot.h"
#include "util.h"
#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "stb_image.h"

using namespace util;

namespace {
    struct Zobrist {
        uint64_t piece[12][64];
        uint64_t blackToMove;
        uint64_t castle[16];
        uint64_t ep[8];

        Zobrist() {
            std::mt19937_64 rng(0x9E3779B97F4A7C15ULL);

            for (auto &a : piece) {
                for (auto &v : a) {
                    v=rng();
                }
            }

            blackToMove=rng();
            for (auto &a : castle) {
                a=rng();
            }

            for (auto &a : ep) {
                a=rng();
            }
        }
    };

    const Zobrist& Z() {
        static Zobrist z;
        return z;
    };
}

static bool pressed = false;
static pieceOnBoard *selected;
static glm::ivec2 moveFrom(-1);

static const int PIECE_COLUMN[] = {
    5, //pawn
    4, //knight
    3, //bishop
    2, //rook
    1, //queen
    0, //king
};

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, int button, int action, int mods) {
    engine *e = (engine *) glfwGetWindowUserPointer(window);

    if (e->playsAs != e->turn) return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        pressed = false;
        moveFrom = {-1, -1};
        selected = nullptr;

        glm::ivec2 sq = e->getHoveredSquare();
        if (sq.x < 0) return;

        if (e->board[sq.x][sq.y] && e->board[sq.x][sq.y]->color != e->playsAs) return;

        moveFrom = sq;
        pressed = true;
        selected = e->board[sq.x][sq.y];

        if (sq.x >= 0) {
            moveFrom = sq;
            pressed = true;
            selected = e->board[sq.x][sq.y];
        }
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        if (!pressed || selected == nullptr) {
            pressed = false;
            moveFrom = {-1, -1};
            selected = nullptr;
            return;
        }

        glm::ivec2 sq = e->getHoveredSquare();

        if (sq == moveFrom || (sq.x < 0 || sq.y < 0)) {
            pressed = false;
            moveFrom = {-1, -1};
            selected = nullptr;
            return;
        }

        if (e->isLegal(sq, moveFrom, *selected)) {
            e->makeMove(moveFrom, sq);
        }
        pressed = false;
        moveFrom = {-1, -1};
        selected = nullptr;
    }
}

bool engine::pathClear(glm::ivec2 from, glm::ivec2 to) {
    glm::ivec2 d = to - from;
    glm::ivec2 step(d.x > 0 ? 1 : (d.x < 0 ? -1 : 0), d.y > 0 ? 1 : (d.y < 0 ? -1 : 0));

    for (glm::ivec2 c = from + step; c != to; c += step) {
        if (board[c.x][c.y] != nullptr) {
            return false;
        }
    }

    return true;
}

bool engine::isSqareValid(glm::ivec2 square, glm::ivec2 pAt, pieceOnBoard p) {
    pieceOnBoard *target = board[square.x][square.y];
    if (target != nullptr) {
        if (target->color == p.color) return false;
    }

    glm::ivec2 d = square - pAt;
    bool straight = d.x == 0 || d.y == 0;
    bool diag = abs(d.x) == abs(d.y);
    bool isValid = false;

    if (p.type == PAWN) {
        int yFlip = (p.color == WHITE) ? 1 : -1;
        int dy = d.y * yFlip;

        if (d.x == 0) {
            if (dy == 1) {
                isValid = target == nullptr;
            } else if (dy == 2 && !p.hasMoved) {
                isValid = target == nullptr && board[pAt.x][pAt.y + yFlip] == nullptr;
            }
        } else if (abs(d.x) == 1 && dy == 1) {
            bool capture = target != nullptr;

            bool enPassant = target == nullptr && square == epSquare;
            if (enPassant) {
                pieceOnBoard *victim = board[square.x][pAt.y];
                enPassant = victim && victim->type == PAWN && victim->color != p.color;
            }

            isValid = capture || enPassant;
        }
    } else if (p.type == KNIGHT) {
        isValid = (abs(d.x) == 2 && abs(d.y) == 1) || (abs(d.x) == 1 && abs(d.y) == 2);
    } else if (p.type == BISHOP) {
        isValid = diag && pathClear(pAt, square);
    } else if (p.type == ROOK) {
        isValid = straight && pathClear(pAt, square);
    } else if (p.type == QUEEN) {
        isValid = (straight || diag) && pathClear(pAt, square);
    } else if (p.type == KING) {
        isValid = abs(d.x) <= 1 && abs(d.y) <= 1;

        if (!isValid && d.y == 0 && abs(d.x) == 2 && !p.hasMoved && target == nullptr) {
            int dir = d.x > 0 ? 1 : -1;
            int rookX = dir > 0 ? 7 : 0;

            pieceOnBoard *r = board[rookX][pAt.y];

            side enemy = p.color == WHITE ? BLACK : WHITE;

            if (r && r->type == ROOK && r->color == p.color && !r->hasMoved && pathClear(pAt, glm::ivec2(rookX, pAt.y))
                && !isSquareAttacked(pAt, enemy) && !isSquareAttacked(pAt + glm::ivec2(dir, 0), enemy) && !
                isSquareAttacked(square, enemy)) {
                isValid = true;
            }
        }
    }

    return isValid;
}

void engine::makeMove(glm::ivec2 from, glm::ivec2 to) {
    lastFrom = from;
    lastTo = to;

    pieceOnBoard *p = board[from.x][from.y];

    if (p->type == PAWN && to.x != from.x && board[to.x][to.y] == nullptr) {
        delete board[to.x][from.y];
        board[to.x][from.y] = nullptr;
    }

    if (p->type == KING && abs(to.x - from.x) == 2) {
        int dir = (to.x - from.x) > 0 ? 1 : -1;
        int rookFrom = dir > 0 ? 7 : 0;
        int rookTo = from.x + dir;
        board[rookTo][from.y] = board[rookFrom][from.y];
        board[rookFrom][from.y] = nullptr;
        board[rookTo][from.y]->hasMoved = true;
    }

    epSquare = (p->type == PAWN && abs(to.y - from.y) == 2) ? glm::ivec2(from.x, (from.y + to.y) / 2) : glm::ivec2(-1);

    delete board[to.x][to.y];
    board[to.x][to.y] = p;
    board[from.x][from.y] = nullptr;
    p->hasMoved = true;
    if (p->type == PAWN && (to.y == 7 || to.y == 0)) p->type = QUEEN;

    turn = turn == WHITE ? BLACK : WHITE;
    history.push_back(hashPosition(turn));
}

int engine::init() {
    info(INFO, "Initializing glfw...");

    //initalize glfw
    glfwInit();

    info(INFO, "Creating window...");

    //window hints
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //setup the window + context
    window = glfwCreateWindow(winSize.x, winSize.y, "Chess", NULL, NULL);
    if (!window) {
        info(ERRO, "Failed to create GLFW window");
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0); //0 = vsync off

    info(INFO, "Loading Glad...");
    //load glad
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        info(ERRO, "Failed to initialize GLAD");
        return -1;
    }

    //enable transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    //start setting up the window and set the window ptr to this engine instance
    glfwSetWindowUserPointer(window, this);

    //set callbacks
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetMouseButtonCallback(window, mouse_callback);

    //set image flip verticallly
    stbi_set_flip_vertically_on_load(true);

    //create shaders
    unsigned int vertShader = compileShader(GL_VERTEX_SHADER, "resources/main.vert");
    unsigned int fragShader = compileShader(GL_FRAGMENT_SHADER, "resources/main.frag");
    if (!vertShader || !fragShader) {
        info(ERRO, "Failed to load main shaders.");
        return -1;
    }

    //link shaders
    shader_program = linkShaders(vertShader, fragShader);
    if (!shader_program) return -1;

    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    board_tex_atlas = loadTexture("resources/Chess_Boards_32x32.png", 4);
    pieces_tex_atlas = loadTexture("resources/Chess_Pieces_32x32.png", 4);
    if (!board_tex_atlas) {
        info(ERRO, "Failed to load board texture Atlas");
        return -1;
    }
    if (!pieces_tex_atlas) {
        info(ERRO, "Failed to load pieces texture Atlas");
        return -1;
    }

    initQuad();

    glUseProgram(shader_program);
    glUniform1i(glGetUniformLocation(shader_program, "tex"), 0);

    resetBoard();

    ai = std::make_unique<bot>(this);

    info(INFO, "Initialized Successfully.");
    return 0;
}

int engine::evaluate() {
    int score = 0, kmg = 0, keg = 0, phase = 0;

    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            pieceOnBoard *p = board[x][y];
            if (!p) continue;

            int sign = (p->color == WHITE) ? 1 : -1;
            int idx = ((p->color == WHITE) ? y : 7 - y) * 8 + x;
            phase += PHASE[p->type];

            if (p->type == KING) {
                kmg += sign * PST[KING][idx];
                keg += sign * KING_EG[idx];
            } else {
                score += sign * (PIECE_VAL[p->type] + PST[p->type][idx]);
            }
        }
    }

    if (phase > 24) phase = 24;

    return score + (kmg * phase + keg * (24 - phase)) / 24;
}

void engine::update() {
    glfwPollEvents();
    if (gameOver) return;

    if (botDone) {
        botThread.join();
        botDone = false;
        botThinking = false;
        makeMove(botFrom, botTo);
    }

    if (botThinking) return;

    if (std::count(history.begin(), history.end(), history.back()) >= 3) {
        info(INFO, "Draw by repetition");
        gameOver = true;
        return;
    }

    if (!hasLegalMove(turn)) {
        info(INFO, inCheck(turn) ? "Checkmate" : "Stalemate");
        gameOver = true;
        return;
    }

    if (turn != playsAs) {
        cancel = false;
        ai->snapshot();
        botThinking = true;
        botThread = std::thread([this] {
            move m = ai->findMove(10, 1500);
            if (!cancel) {
                botFrom = m.from;
                botTo = m.to;
            }
            botDone = true;
        });
    }

    static bool lastF = false;
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) {
        if (!lastF) {
            setPlayer(playsAs == WHITE ? BLACK : WHITE);
            lastF = true;
        }
    } else {
        lastF = false;
    }
}

void engine::render() {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    double now = glfwGetTime();
    float dt = now - lastFrameTime;
    lastFrameTime = now;

    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shader_program);
    glUniform2f(glGetUniformLocation(shader_program, "uRes"), (float) w, (float) h);

    boardLayout b = getBoardLayout();
    float sq = b.sq;
    glm::vec2 origin = b.origin;

    GLint tintLoc = glGetUniformLocation(shader_program, "uTint");

    //draw board
    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            bool showDot = pressed && selected && isLegal(glm::ivec2(x, y), moveFrom, *selected);
            glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), showDot);

            glm::ivec2 s(x, y);
            if (s == lastFrom || s == lastTo) {
                glUniform4f(tintLoc, 1.0f, 0.85f, 0.2f, 0.45f);
            } else {
                glUniform4f(tintLoc, 0.0f, 0.0f, 0.0f, 0.0f);
            }

            if (inCheck(turn) && (board[x][y] == nullptr ? false : (board[x][y]->type == KING && board[x][y]->color == turn))) {
                glUniform4f(tintLoc, 1.0f, 0.0f, 0.0f, 0.45f);
            }

            glm::ivec2 v = viewSquare(x, y);
            int col = ((x + y) % 2 == 0) ? 1 : 0;
            drawTile(board_tex_atlas, boardTexSize, glm::ivec2(col, boardImage), origin + glm::vec2(v) * sq, glm::vec2(sq));
        }
    }

    glUniform4f(tintLoc, 0.0f, 0.0f, 0.0f, 0.0f);
    glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), 0);

    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            bool showDot = pressed && selected && isLegal(glm::ivec2(x, y), moveFrom, *selected);
            glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), showDot);

            pieceOnBoard *p = board[x][y];
            if (!p) continue;

            glm::ivec2 v = viewSquare(x, y);
            drawPiece(p->type, p->color, origin + glm::vec2(v) * sq, sq);
        }
    }

    glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), 0);

    float target = 0.5f + 0.5f * std::tanh(evaluate() / 400.0f);
    eval += (target - eval) * std::min(1.0f, dt * 8.0f);

    float bw = sq * 0.3f;
    float bh = sq * 8.0f;
    glm::vec2 barPos(origin.x - bw - sq * 0.15f, origin.y);

    drawRect(barPos, glm::vec2(bw, bh), glm::vec4(0.15f, 0.15f, 0.15f, 1.0f));
    drawRect(barPos, glm::vec2(bw, bh * eval), glm::vec4(0.92f, 0.92f, 0.92f, 1.0f));
    drawRect(barPos + glm::vec2(0, bh * 0.5f - 1), glm::vec2(bw, 2), glm::vec4(0.5f, 0.5f, 0.5f, 1.0f));

    glfwSwapBuffers(window);
}

void engine::initQuad() {
    float verts[] = {
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f
    };

    unsigned int idx[] = {0, 1, 2, 2, 3, 0};

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void engine::drawTile(unsigned int texture, glm::ivec2 texSize, glm::ivec2 tilePos, glm::vec2 pos, glm::vec2 size) {
    UV uv = uvTile(texSize, tilePos);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glUniform2f(glGetUniformLocation(shader_program, "uPos"), pos.x, pos.y);
    glUniform2f(glGetUniformLocation(shader_program, "uSize"), size.x, size.y);
    glUniform4f(glGetUniformLocation(shader_program, "uUV"), uv.min.x, uv.min.y, uv.max.x, uv.max.y);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void engine::drawPiece(piece p, side s, glm::vec2 pos, float size) {
    drawTile(pieces_tex_atlas, piecesTexSize, glm::ivec2(PIECE_COLUMN[p] + s, piecesImage), pos, glm::vec2(size));
}

boardLayout engine::getBoardLayout() {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    float sq = std::floor(std::min(w, h) / 8.0f);

    glm::vec2 origin(std::floor((w - sq * 8) / 2.0f), std::floor((h - sq * 8) / 2.0f));

    return {origin, sq};
}

glm::ivec2 engine::getHoveredSquare() {
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);

    int ww, wh, fw, fh;
    glfwGetWindowSize(window, &ww, &wh);
    glfwGetFramebufferSize(window, &fw, &fh);

    float px = (float) (mx * fw / ww);
    float py = (float) (fh - my * fh / wh);

    boardLayout b = getBoardLayout();
    int x = (int) std::floor((px - b.origin.x) / b.sq);
    int y = (int) std::floor((py - b.origin.y) / b.sq);

    if (x < 0 || x > 7 || y < 0 || y > 7) {
        return glm::ivec2(-1);
    }

    return viewSquare(x, y);
}

void engine::setPlayer(side s) {
    stopBot();

    playsAs = s;
    turn = WHITE;
    gameOver = false;
    eval = 0.5f;

    pressed = false;
    selected = nullptr;
    moveFrom = {-1, -1};

    resetBoard();
}

void engine::resetBoard() {
    for (auto &col: board) {
        for (auto &p: col) {
            delete p;
        }
    }

    board.assign(8, std::vector<pieceOnBoard *>(8, nullptr));

    lastFrom = lastTo = epSquare = glm::ivec2(-1);

    piece back[8] = {ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK};
    for (int x = 0; x < 8; x++) {
        board[x][0] = new pieceOnBoard{WHITE, back[x]};
        board[x][1] = new pieceOnBoard{WHITE, PAWN};
        board[x][6] = new pieceOnBoard{BLACK, PAWN};
        board[x][7] = new pieceOnBoard{BLACK, back[x]};
    }

    history.clear();
    history.push_back(hashPosition(turn));
}

void engine::drawRect(glm::vec2 pos, glm::vec2 size, glm::vec4 col) {
    glUniform1i(glGetUniformLocation(shader_program, "uSolid"), 1);
    glUniform4f(glGetUniformLocation(shader_program, "uColor"), col.r, col.g, col.b, col.a);
    glUniform2f(glGetUniformLocation(shader_program, "uPos"), pos.x, pos.y);
    glUniform2f(glGetUniformLocation(shader_program, "uSize"), size.x, size.y);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    glUniform1i(glGetUniformLocation(shader_program, "uSolid"), 0);
}

bool engine::attacks(glm::ivec2 from, glm::ivec2 to, const pieceOnBoard &p) {
    glm::ivec2 d = to - from;

    if (d == glm::ivec2(0)) return false;

    bool straight = d.x == 0 || d.y == 0;
    bool diag = abs(d.x) == abs(d.y);

    switch (p.type) {
        case PAWN: return abs(d.x) == 1 && d.y == (p.color == WHITE ? 1 : -1);
        case KNIGHT: return (abs(d.x) == 2 && abs(d.y) == 1) || (abs(d.x) == 1 && abs(d.y) == 2);
        case BISHOP: return diag && pathClear(from, to);
        case ROOK: return straight && pathClear(from, to);
        case QUEEN: return (straight || diag) && pathClear(from, to);
        case KING: return abs(d.x) <= 1 && abs(d.y) <= 1;
    }
    return false;
}

bool engine::isSquareAttacked(glm::ivec2 sq, side by) {
    static const int KN[8][2] = {{1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1},{-1,2}};
    static const int DIR[8][2] = {{1,0}, {-1,0},{0,1}, {0,-1}, {1,1}, {1,-1},{-1,1},{-1,-1}};

    auto at = [&](int x, int y) {
        return (x >= 0 && x < 8 && y >= 0 && y < 8) ? board[x][y] : nullptr;
    };

    int py = sq.y + (by == WHITE ? -1 : 1);
    for (int dx = -1; dx <= 1; dx += 2) {
        pieceOnBoard *p = at(sq.x + dx, py);
        if (p && p->color == by && p->type == PAWN) return true;
    }

    for (auto &o : KN) {
        pieceOnBoard *p = at(sq.x + o[0], sq.y + o[1]);
        if (p && p->color == by && p->type == KNIGHT) return true;
    }

    for (int d=0; d<8; d++) {
        int x = sq.x + DIR[d][0], y = sq.y + DIR[d][1];

        for (int step = 1; x >= 0 && x < 8 && y >= 0 && y < 8; step++) {
            pieceOnBoard *p = board[x][y];
            if (p) {
                if (p->color == by) {
                    bool diag = d >= 4;
                    if (p->type == QUEEN) return true;
                    if (diag && p->type == BISHOP) return true;
                    if (!diag && p->type == ROOK) return true;
                    if (step == 1 && p->type == KING) return true;
                }
                break;
            }

            x += DIR[d][0];
            y += DIR[d][1];
        }
    }

    return false;
}

bool engine::inCheck(side s) {
    side enemy = s == WHITE ? BLACK : WHITE;

    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            pieceOnBoard *p = board[x][y];
            if (p && p->type == KING && p->color == s) {
                return isSquareAttacked({x, y}, enemy);
            }
        }
    }

    return false;
}

bool engine::leavesKingSafe(glm::ivec2 to, glm::ivec2 from) {
    pieceOnBoard* mover = board[from.x][from.y];
    pieceOnBoard* captured = board[to.x][to.y];

    glm::ivec2 epPos(-1);
    pieceOnBoard* epVic = nullptr;
    if (mover->type == PAWN && to.x != from.x && captured == nullptr) {
        epPos = {to.x, from.y};
        epVic = board[epPos.x][epPos.y];
        board[epPos.x][epPos.y] = nullptr;
    }

    board[to.x][to.y] = mover;
    board[from.x][from.y] = nullptr;

    bool ok = !inCheck(mover->color);

    board[from.x][from.y] = mover;
    board[to.x][to.y] = captured;
    if (epVic) board[epPos.x][epPos.y] = epVic;
    return ok;
}

bool engine::isLegal(glm::ivec2 to, glm::ivec2 from, pieceOnBoard p) {
    return isSqareValid(to, from, p) && leavesKingSafe(to, from);
}

bool engine::hasLegalMove(side s) {
    for (int fx = 0; fx < 8; fx++) {
        for (int fy = 0; fy < 8; fy++) {
            pieceOnBoard *p = board[fx][fy];
            if (!p || p->color != s) continue;

            for (int tx = 0; tx < 8; tx++) {
                for (int ty = 0; ty < 8; ty++) {
                    if (isLegal({tx, ty}, {fx, fy}, *p)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

void engine::stopBot() {
    if (!botThread.joinable()) return;

    cancel = true;
    botThread.join();
    botThinking = false;
    botDone = false;
    cancel = false;
}

uint64_t engine::hashPosition(side toMove) {
    const Zobrist &z = Z();
    uint64_t h = 0;

    for (int x=0; x<8; x++) {
        for (int y=0; y<8; y++) {
            pieceOnBoard *p = board[x][y];
            if (p) h ^= z.piece[p->type + (p->color == BLACK ? 6 : 0)][x * 8 + y];
        }
    }

    auto unmoved = [&](int x, int y, piece t, side c) {
        pieceOnBoard *p = board[x][y];
        return p && p->type == t && p->color == c && !p->hasMoved;
    };

    int mask = 0;
    if (unmoved(4, 0, KING, WHITE)) {
        if (unmoved(7, 0, ROOK, WHITE)) mask |= 1;
        if (unmoved(0, 0, ROOK, WHITE)) mask |= 2;
    }

    if (unmoved(4, 7, KING, BLACK)) {
        if (unmoved(7, 7, ROOK, BLACK)) mask |= 4;
        if (unmoved(0, 7, ROOK, BLACK)) mask |= 8;
    }

    h ^= z.castle[mask];

    if (epSquare.x >= 0) h ^= z.ep[epSquare.x];
    if (toMove == BLACK) h ^= z.blackToMove;

    return h;
}

engine::engine() {
}

engine::~engine() {
    stopBot();
}
