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
#include "format.h"
#define WLENGINE_HANDLE_OPENGL 1
#ifndef WL_ZORDS
#define WL_ZORDS 16
#endif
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
            default: 
              return;
          }
        }

        int64_t uploadTexture(uint8_t* data, int64_t x, int64_t y, texture_format format); 
        void drawSolidRect(ssize_t layer, rend::vec2<int64_t> pos, rend::vec2<int64_t> size, rend::vec4<float> col) {
          switch (rend) {
            case render_backend::OPENGL:
              glWorker->schedule_solidrect(layer, pos, size, col);
              return;
            default: 
              return;
          }
        }
        void schedule_textured(ssize_t layer, rend::vec2<int64_t> pos, rend::vec2<int64_t> size, int64_t texture_id, rend::vec4<int64_t> uvs) {
          switch (rend) {
            case render_backend::OPENGL:
              glWorker->schedule_textured(layer, pos, size, texture_id, uvs);
              return;
            default: 
              return;
          }
        }
        void draw() {
          switch (rend) {
            case render_backend::OPENGL:
              glWorker->schedule_textured(layer, pos, size, texture_id, uvs);
              return;
            default: 
              return;
          }
        }
        void clear() {
          switch (rend) {
            case render_backend::OPENGL:
              glWorker->schedule_textured(layer, pos, size, texture_id, uvs);
              return;
            default: 
              return;
          }
        }
    };
  }
}
