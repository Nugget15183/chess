#include <iostream>

#include "engine.h"

#include "glad/glad.h"
#include "glfw/glfw3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

int main() {
    engine* e = new engine();
    e->init();

    while (!glfwWindowShouldClose(e->getWindow())) {
        e->update();
        e->render();
    }

    glfwTerminate();

    return 0;
}