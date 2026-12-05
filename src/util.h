//
// Created by conte on 12/3/2026.
//

#ifndef CHESS_UTIL_H
#define CHESS_UTIL_H
#include <iostream>
#include <ostream>
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include "glm/glm.hpp"

#include "glad/glad.h"
#include <GLFW/glfw3.h>

#include "stb_image.h"

namespace util {
    enum logLevel {
        INFO,
        WARN,
        ERRO,
    };

    struct UV {
        glm::vec2 min;
        glm::vec2 max;

        UV(glm::vec2 min, glm::vec2 max) {
            this->min = min;
            this->max = max;
        }
    };

    void info(logLevel level, std::string str) {
        std::string prefix = "";
        switch (level) {
            case INFO: prefix = "[INFO] "; break;
            case WARN: prefix = "[WARN] "; break;
            case ERRO: prefix = "[ERRO] "; break;
        }

        std::cout << prefix << str << std::endl;
    }

    std::string readFile(const char* src) {
        std::ifstream file(src, std::ios::binary);
        if (!file.is_open()) {
            info(ERRO, "Failed to open file at " + std::string(src));
            return "";
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    unsigned int compileShader(unsigned int type, const char* source) {
        std::string code = readFile(source);
        const char* src = code.c_str();

        unsigned int id = glCreateShader(type);

        glShaderSource(id, 1, &src, NULL);
        glCompileShader(id);

        int success;
        char infoLog[512];
        glGetShaderiv(id, GL_COMPILE_STATUS, &success);

        if (!success) {
            glGetShaderInfoLog(id, 512, NULL, infoLog);
            info(ERRO, infoLog);
            return 0;
        }

        return id;
    }

    unsigned int linkShaders(unsigned int vert, unsigned int frag) {
        unsigned int id = glCreateProgram();

        glAttachShader(id, vert);
        glAttachShader(id, frag);
        glLinkProgram(id);

        int success;
        char infoLog[512];
        glGetProgramiv(id, GL_LINK_STATUS, &success);

        if (!success) {
            glGetProgramInfoLog(id, 512, NULL, infoLog);
            info(ERRO, infoLog);
            return 0;
        }

        return id;
    }

    unsigned int loadTexture(const char* path, int dchannels) {
        int width, height, channels;
        unsigned char* data = stbi_load(path, &width, &height, &channels, dchannels);

        if (!data) {
            info(ERRO, "Failed to load texture: " + std::string(stbi_failure_reason()));
            return 0;
        }

        unsigned int texId;

        glGenTextures(1, &texId);
        glBindTexture(GL_TEXTURE_2D, texId);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_NEAREST);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        stbi_image_free(data);

        return texId;
    }

    inline UV uvTile(glm::ivec2 imgSize, glm::ivec2 tilePos, int tileSize = 32) {
        float u0 = (tilePos.x * tileSize) / (float)imgSize.x;
        float u1 = ((tilePos.x + 1) * tileSize) / (float)imgSize.x;

        float v1 = 1.0f - (tilePos.y * tileSize) / (float)imgSize.y;
        float v0 = 1.0f - ((tilePos.y + 1) * tileSize) / (float)imgSize.y;

        return { {u0, v0}, {u1, v1} };
    }

    inline glm::ivec2 rotate(glm::ivec2 v) {
        return glm::ivec2(v.y, -v.x);
    }
}

#endif //CHESS_UTIL_H