#include "engine.h"

#include "util.h"
#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "stb_image.h"

using namespace util;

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
    static bool pressed = false;
    static pieceOnBoard* selected;
    static glm::ivec2 moveFrom(-1);

    engine *e = (engine*)glfwGetWindowUserPointer(window);

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (pressed)return;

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

        if (sq==moveFrom) {
            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;
            return;
        }

        if (sq.x<0 || sq.y<0) {
            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;
            return;
        }

        if (e->isSqaureValid(sq, moveFrom, selected->type)) {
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

            e->board[sq.x][sq.y] = selected;
            e->board[moveFrom.x][moveFrom.y] = nullptr;

            pressed = false;
            moveFrom = {-1,-1};
            selected = nullptr;
        }
    }
}

//temp
bool engine::isSqaureValid(glm::ivec2 square, glm::ivec2 pAt, piece p) {
    return true;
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

    info(INFO, "Initialized Successfully.");
    return 0;
}

void engine::update() {
    glfwPollEvents();
}

void engine::render() {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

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
            int col = ((x+y)%2==0) ? 1 : 0;
            drawTile(board_tex_atlas, boardTexSize, glm::ivec2(col,boardImage), origin + glm::vec2(x,y)*sq, glm::vec2(sq));
        }
    }

    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            pieceOnBoard* p = board[x][y];
            if (!p) continue;
            drawPiece(p->type, p->color, origin + glm::vec2(x, y) * sq, sq);
        }
    }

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

    piece back[8] = { ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK };
    for (int x = 0; x < 8; x++) {
        board[x][0] = new pieceOnBoard{ WHITE, back[x] };
        board[x][1] = new pieceOnBoard{ WHITE, PAWN };
        board[x][6] = new pieceOnBoard{ BLACK, PAWN };
        board[x][7] = new pieceOnBoard{ BLACK, back[x] };
    }
}
