#include <GLFW/glfw3.h>
#include <iostream>

#define RENDGL_PARAM_VSYNC 1

int InitRender() {
    return glfwInit();
}

int WindowOpen(int dimensions[2], const std::string* name, unsigned char flags) {
    GLFWwindow* window = glfwCreateWindow(800, 600, "WL engine", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    return 0;
}
/*
  /------------\
  | Don't ask  |
  | Why there  |
  | is a cube  |
  | mid-code   |
  |            |
  \------------/
                */
int DrawPixelsBuf(unsigned char* buf[3], unsigned char* buf2[2][3]) {
    return 1;
}
