//
// Created by conte on 12/3/2026.
//

#ifndef CHESS_ENGINE_H
#define CHESS_ENGINE_H

#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "glm/glm.hpp"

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
};

//handles rendering and gameplay
class engine {
public:
    int init();

    void update();
    void render();

    void resign();

    void resetBoard();

    bool isSqaureValid(glm::ivec2 square, glm::ivec2 pAt, piece p);

    std::vector<std::vector<pieceOnBoard*>> board;

    boardLayout getBoardLayout();
    glm::ivec2 getHoveredSquare();

    GLFWwindow* getWindow() {return window;};

    glm::ivec2 piecesTexSize = glm::ivec2(384, 3200);
    glm::ivec2 boardTexSize = glm::ivec2(64, 3520);
private:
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
};


#endif //CHESS_ENGINE_H