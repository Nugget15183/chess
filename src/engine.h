//
// Created by conte on 12/3/2026.
//

#ifndef CHESS_ENGINE_H
#define CHESS_ENGINE_H

#include <memory>

#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "glm/glm.hpp"

class bot;

static const int PIECE_VAL[] = {
    100, //pawn
    320, //knight
    330, //bishop
    500, //rook
    900, //queen
    0, //king
};

enum piece {
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
};

//y offset
enum side {
    WHITE = 0,
    BLACK = 6
};

struct boardLayout {
    glm::vec2 origin;
    float sq;
};

struct pieceOnBoard {
    side color;
    piece type;
    bool drawCircle = false;
    bool hasMoved = false;
};

//handles rendering and gameplay
class engine {
public:
    engine();
    ~engine();

    int init();

    void update();
    void render();
    void resign();
    void resetBoard();

    bool isSqareValid(glm::ivec2 square, glm::ivec2 pAt, pieceOnBoard p);
    bool attacks(glm::ivec2 from, glm::ivec2 to, const pieceOnBoard& p);
    bool isSquareAttacked(glm::ivec2 sq, side by);
    bool inCheck(side s);
    bool isLegal(glm::ivec2 to, glm::ivec2 from, pieceOnBoard p);
    bool hasLegalMove(side s);
    void makeMove(glm::ivec2 from, glm::ivec2 to);

    int evaluate();

    std::vector<std::vector<pieceOnBoard*>> board;

    boardLayout getBoardLayout();
    glm::ivec2 getHoveredSquare();

    GLFWwindow* getWindow() {return window;};

    glm::ivec2 piecesTexSize = glm::ivec2(384, 3200);
    glm::ivec2 boardTexSize = glm::ivec2(64, 3520);
    glm::ivec2 epSquare=glm::ivec2(-1);

    side playsAs = WHITE;
    side turn = WHITE;

    //0 to 1, game is in blacks favor -> whites
    float eval = 0.5f;
    double lastFrameTime = 0.0;
    bool gameOver = false;

    glm::ivec2 lastFrom = glm::ivec2(-1);
    glm::ivec2 lastTo = glm::ivec2(-1);
private:
    std::unique_ptr<bot> ai;

    unsigned int shader_program;

    unsigned int board_tex_atlas;
    unsigned int pieces_tex_atlas;

    unsigned int vao = 0, vbo = 0, ebo = 0;

    int piecesImage = 0;
    int boardImage = 1;

    GLFWwindow* window;
    glm::vec2 winSize = {800, 600};

    void initQuad();
    void drawTile(unsigned int texture, glm::ivec2 texSize, glm::ivec2 tilePos, glm::vec2 pos, glm::vec2 size);
    void drawPiece(piece p, side s, glm::vec2 pos, float size);
    bool pathClear(glm::ivec2 from, glm::ivec2 to);
    void drawRect(glm::vec2 pos, glm::vec2 size, glm::vec4 col);
};


#endif //CHESS_ENGINE_H