#include "engine.h"

#include "bot.h"
#include "util.h"
#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "stb_image.h"


using namespace util;

static bool pressed = false;
static pieceOnBoard* selected;
static glm::ivec2 moveFrom(-1);

static const int PIECE_COLUMN[] = {
    5, //pawn
    4, //knight
    3, //bishop
    2, //rook
    1, //queen
    0, //king
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, int button, int action, int mods) {
    engine *e = (engine*)glfwGetWindowUserPointer(window);

    if (e->playsAs != e->turn) return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        pressed = false;
        moveFrom = {-1,-1};
        selected = nullptr;

        glm::ivec2 sq = e->getHoveredSquare();

        if (sq.x>=0) {
            moveFrom = sq;
            pressed = true;
            selected = e->board[sq.x][sq.y];
        }
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        if (!pressed || selected==nullptr) {
            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;
            return;
        }

        glm::ivec2 sq = e->getHoveredSquare();

        if (sq==moveFrom || (sq.x<0 || sq.y<0)) {
            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;
            return;
        }

        if (e->isSqareValid(sq, moveFrom, *selected)) {
            pieceOnBoard *taking = e->board[sq.x][sq.y];
            if (taking != nullptr) {
                if (taking->color==selected->color) {
                    pressed = false;
                    moveFrom = {-1,-1};
                    selected = nullptr;
                    return;
                }
                info(INFO, "Captured piece");
            }

            if (selected->type == PAWN && sq.x != moveFrom.x && e->board[sq.x][sq.y] == nullptr) {
                delete e->board[sq.x][moveFrom.y];
                e->board[sq.x][moveFrom.y]=nullptr;
                info(INFO, "en passant");
            }

            if (selected->type == PAWN && abs(sq.y - moveFrom.y) == 2) {
                e->epSquare = glm::ivec2(moveFrom.x, (moveFrom.y + sq.y) / 2);
            } else {
                e->epSquare = glm::ivec2(-1);
            }

            e->board[sq.x][sq.y] = selected;
            e->board[moveFrom.x][moveFrom.y] = nullptr;

            selected->hasMoved = true;
            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;

            e->turn = e->playsAs == WHITE ? BLACK : WHITE;;
        } else {
            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;
        }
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
    pieceOnBoard* target = board[square.x][square.y];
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
                pieceOnBoard* victim = board[square.x][pAt.y];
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
    }

    return isValid;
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
    glfwSwapInterval(0);//0 = vsync off

    info(INFO, "Loading Glad...");
    //load glad
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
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
    if (!vertShader || !fragShader) { info(ERRO, "Failed to load main shaders."); return -1; }

    //link shaders
    shader_program = linkShaders(vertShader, fragShader);
    if (!shader_program) return -1;

    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    board_tex_atlas = loadTexture("resources/Chess_Boards_32x32.png", 4);
    pieces_tex_atlas = loadTexture("resources/Chess_Pieces_32x32.png", 4);
    if (!board_tex_atlas) { info(ERRO, "Failed to load board texture Atlas"); return -1; }
    if (!pieces_tex_atlas) { info(ERRO, "Failed to load pieces texture Atlas"); return -1; }

    initQuad();

    glUseProgram(shader_program);
    glUniform1i(glGetUniformLocation(shader_program, "tex"), 0);

    resetBoard();

    ai = std::make_unique<bot>(this);

    info(INFO, "Initialized Successfully.");
    return 0;
}

int engine::evaluate() {
    int score = 0;

    for (int x=0; x < 8; x++) {
        for (int y=0; y < 8; y++) {
            pieceOnBoard* p = board[x][y];
            if (p != nullptr) {
                score += (p->color == WHITE ? 1 : -1) * PIECE_VAL[p->type];
            }
        }
    }

    return score;
}

void engine::update() {
    glfwPollEvents();
    if (turn != playsAs) {
        ai->botMove(3);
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
    glUniform2f(glGetUniformLocation(shader_program, "uRes"), (float)w, (float)h);

    boardLayout b = getBoardLayout();
    float sq = b.sq;
    glm::vec2 origin = b.origin;

    //draw board
    for (int x=0; x<8; x++) {
        for (int y=0; y<8; y++) {
            bool showDot = pressed && selected && isSqareValid(glm::ivec2(x,y), moveFrom, *selected);
            glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), showDot);

            int col = ((x+y)%2==0) ? 1 : 0;
            drawTile(board_tex_atlas, boardTexSize, glm::ivec2(col,boardImage), origin + glm::vec2(x,y)*sq, glm::vec2(sq));
        }
    }

    glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), 0);

    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            bool showDot = pressed && selected && isSqareValid(glm::ivec2(x,y), moveFrom, *selected);
            glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), showDot);

            pieceOnBoard* p = board[x][y];
            if (!p) continue;

            drawPiece(p->type, p->color, origin + glm::vec2(x, y) * sq, sq);
        }
    }

    glUniform1i(glGetUniformLocation(shader_program, "drawCircle"), 0);

    float target = 0.5f + 0.5f * std::tanh(evaluate() / 400.0f);
    eval += (target - eval) * std::min(1.0f, dt * 8.0f);

    float bw = sq * 0.3f;
    float bh = sq * 8.0f;
    glm::vec2 barPos(origin.x - bw - sq * 0.15f, origin.y);

    drawRect(barPos, glm::vec2(bw, bh), glm::vec4(0.15f, 0.15f, 0.15f, 1.0f));
    drawRect(barPos, glm::vec2(bw, bh*eval), glm::vec4(0.92f, 0.92f, 0.92f, 1.0f));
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

    unsigned int idx[] = {0,1,2,2,3,0};

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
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

    float sq = std::floor(std::min(w, h)/8.0f);

    glm::vec2 origin(std::floor((w-sq*8)/2.0f), std::floor((h-sq*8)/2.0f));

    return {origin, sq};
}

glm::ivec2 engine::getHoveredSquare() {
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);

    int ww, wh, fw, fh;
    glfwGetWindowSize(window, &ww, &wh);
    glfwGetFramebufferSize(window, &fw, &fh);

    float px = (float)(mx * fw / ww);
    float py = (float)(fh - my * fh / wh);

    boardLayout b = getBoardLayout();
    int x = (int)std::floor((px-b.origin.x)/b.sq);
    int y = (int)std::floor((py-b.origin.y)/b.sq);

    if (x<0 || x>7 || y<0 || y>7) {
        return glm::ivec2(-1);
    }

    return glm::ivec2(x, y);
}

void engine::resetBoard() {
    for (auto& col : board) {
        for (auto& p : col) {
            delete p;
        }
    }

    board.assign(8, std::vector<pieceOnBoard*>(8,nullptr));

    epSquare = glm::ivec2(-1);

    piece back[8] = { ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK };
    for (int x = 0; x < 8; x++) {
        board[x][0] = new pieceOnBoard{ WHITE, back[x] };
        board[x][1] = new pieceOnBoard{ WHITE, PAWN };
        board[x][6] = new pieceOnBoard{ BLACK, PAWN };
        board[x][7] = new pieceOnBoard{ BLACK, back[x] };
    }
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

engine::engine() {}
engine::~engine() {}

