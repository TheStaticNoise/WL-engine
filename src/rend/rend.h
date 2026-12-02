#pragma once
#include <iostream>
#include <stdexcept>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "gl/gl.h"
#include <cstdint>
#include <optional>
#include "vecx.h"
#include "window/graph.h"

#define WLENGINE_HANDLE_OPENGL 1
namespace WL_engine {
  namespace rend {
    enum class render_backend: uint8_t {NONE, OPENGL, VULKAN, SDL}; 
    class Instance {
      private:
        GLFWwindow* window;
        gl::Instance* glWorker = nullptr;
        render_backend rend;
        void init_gl() {
          glWorker = new gl::Instance; 
        }
      public:
        Instance(render_backend back) {
          if (!glfwInit()) throw std::runtime_error("GLFW INIT ERR");
          switch (back) {
            case render_backend::NONE:
              init_gl();
              break;
            case render_backend::OPENGL:
              init_gl();
              break;
            default:
              throw std::runtime_error("REND INIT ERR");
          }
        }

        int create_window(graph::window_config cfg) {
          window = graph::create_window(cfg);
          if (!window) {
            glfwTerminate();
            return -1;
          }
          glfwMakeContextCurrent(window);
          return 0;
        }
        void set_backend(render_backend render) {
          rend = render;
        }
        void init_backend() {
          switch (rend) {
            case render_backend::NONE:
              return;
            case render_backend::OPENGL: 
              init_gl();
              break;
          }
        }

        
    };

    int DrawPixelsBuf(unsigned char* buf, int width, int height, int channels);
  }
}
