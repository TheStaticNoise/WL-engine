#pragma once
#include <iostream>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "gl/gl.h"

#define WLENGINE_HANDLE_OPENGL 1
namespace WL_engine {
  namespace render {
    class Instance {
      private:
        GLFWwindow* GLwindow;
        unsigned char current_worker = NULL; // WLENGINE_HANDLE_x
      public:
        struct {
          int (*rendererInit)(int) = nullptr;  // pointer to function taking int, returning int
          void* (*windowOpen)(int (*) [2], std::string*, unsigned char) = nullptr; // should call set_handle after!
          int (*drawPixelsBuf)() = nullptr;
          int (*combineBuf)(/* buffer params */) = nullptr;
          int (*flipBuffer)(/* buffer params */) = nullptr;
          int (*closeRender)() = nullptr;
        } renderInstance;

        int InitRender() {
          return glfwInit();
        }

        int WindowOpen(int dimensions[2], const char* name, unsigned char flags) {
          GLFWwindow* window = glfwCreateWindow(dimensions[0], dimensions[1], name, NULL, NULL);
          if (!window) {
            glfwTerminate();
            return -1;
          }
          glfwMakeContextCurrent(window);
          return 0;
        }


        void set_worker(unsigned char who) {current_worker = who;}
        unsigned char set_handle(void* handle) {
          switch (current_worker) {
            case (WLENGINE_HANDLE_OPENGL):
              GLwindow = (GLFWwindow *) handle;
              break;
            case ((int) NULL):
              std::cerr << "[WL ENGINE [render.h]] Worker not set! <MED>" << std::endl;
              return -1;  // lazy way to write 255, I do that //
            default:
              std::cerr << "[WL ENGINE [render.h]] Unknown type! <CRIT>" << std::endl;
              return -2;
          }
          return 0;
        }
    };

    int DrawPixelsBuf(unsigned char* buf, int width, int height, int channels);
  }
}
