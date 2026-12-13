#pragma once

#include <iostream>
#include <stdexcept>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "gl/gl.h"
#include "img.h"
#include <cstdint>
#include <optional>
#include "../logic/events.h"
#include "vecx.h"
#include "../interface/event.h"
#include "window/graph.h"
#include "format.h"
#define WLENGINE_HANDLE_OPENGL 1
#ifndef WL_ZORDS
#define WL_ZORDS 16
#endif
namespace WL_engine {
  namespace rend {
    struct windata {
      int64_t x, y, fx, fy;
    };
    WL_engine::events::EventClient cl;
    static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
      glViewport(0, 0, width, height);
      auto ptr = glfwGetWindowUserPointer(window);
      windata* data = static_cast<windata*>(ptr);
      data->fx = width;
      data->fy = height;
      cl.broadcast(WL_engine::defines::signal(WL_engine::defines::events::fbResize));
    }
    static void size_callback(GLFWwindow* window, int width, int height) {
      glViewport(0, 0, width, height);
      auto ptr = glfwGetWindowUserPointer(window);
      windata* data = static_cast<windata*>(ptr);
      data->x = width;
      data->y = height;
      cl.broadcast(WL_engine::defines::signal(WL_engine::defines::events::resize));
    }
    enum class render_backend: uint8_t {NONE, OPENGL, VULKAN, SDL}; 
    class Instance {
      private:
        GLFWwindow* window;
        gl::Instance* glWorker = nullptr;
        windata data = {
          .x = 0,
          .y = 0,
          .fx = 0,
          .fy = 0
        };
        render_backend rend;
        void init_gl() {
          glWorker = new gl::Instance; 
        }
      public:
        windata get_windata() {           
          int x, y;
          glfwGetFramebufferSize(window, &x, &y);
          data.fx = x;
          data.fy = y;   return data;}
        int create_window(graph::window_config cfg) {
          window = graph::create_window(cfg);
          if (!window) {
            glfwTerminate();
            return -1;
          }
          glfwMakeContextCurrent(window);
          return 0;
        }

        inline bool should_close() {
          return glfwWindowShouldClose(window);
        }
        inline void set_keycall(GLFWkeyfun callback) {
          glfwSetKeyCallback(window, callback);
        }

        Instance(render_backend back, graph::window_config cfg) {
          if (!glfwInit()) throw std::runtime_error("GLFW INIT ERR");
          if (create_window(cfg)) throw std::runtime_error("GLFW WINDOW ERR");
          int x, y;
          glfwMakeContextCurrent(window);
          glfwGetFramebufferSize(window, &x, &y);
          //glViewport(0, 0, x, y);
          glfwSetWindowUserPointer(window, &data);
          glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
          glfwSetWindowSizeCallback(window, size_callback);
          glfwGetFramebufferSize(window, &x, &y);
          data.fx = x;   // add
          data.fy = y;   // add
          switch (back) {
            case render_backend::NONE:
            case render_backend::OPENGL:
              init_gl();
              set_backend(render_backend::OPENGL);
              glWorker->set_canvasSize({x, y});
              glViewport(0, 0, x, y);
              break;
            default:
              throw std::runtime_error("REND INIT ERR");
          }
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

        int64_t uploadTexture(uint8_t* data, int64_t x, int64_t y, texture_format format) {
          switch (rend) {
            case render_backend::NONE:
              return -1;
            case render_backend::OPENGL: 
              return glWorker->uploadTexture(data, x, y, format);
              break;
            default: 
              return -1;
          }

        } 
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
          glfwMakeContextCurrent(window);
          switch (rend) {
            case render_backend::OPENGL:
              glWorker->draw();
              return;
            default: 
              return;
          }
        }
        void clear() {
          switch (rend) {
            case render_backend::OPENGL:
              glfwMakeContextCurrent(window);
              glClearColor(0.4f, 0.0f, 0.4f, 1.0f);
              glClear(GL_COLOR_BUFFER_BIT);
              glWorker->clear_obj();
              return;
            default:
              return;
          }
        }
        int64_t load_img(std::string path) {
          WL_engine::image::Image img(path);
          auto x = img.get_data();
          auto y = img.size();
          return uploadTexture(x, y[0], y[1], texture_format::rgba8);
        }
        void swap() {
          glfwSwapBuffers(window);
        }
    };
  }
}
