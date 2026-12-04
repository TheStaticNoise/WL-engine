#pragma once
#include <filesystem>
#include <new>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <sys/types.h>
#include <vector>
#include <array>
#include "../vecx.h"
#include "../../../external/glad/include/glad/gl.h"
#include <variant>
#include "../format.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <exception>

#ifndef WL_ZORDS
#define WL_ZORDS 16
#endif

namespace WL_engine::rend::gl {
  static const char* WL_simpleVertex = 
    "#version 330 core\n"
    "layout (location = 0) in vec2 posData;\n"
    "layout (location = 1) in vec4 Coldata;\n"
    "out vec4 col;\n"
    "void main() {\n"
    " gl_Position=vec4(posData, 0.0, 1.0);\n"
    " col = Coldata;\n"
    "}";
  static const char* WL_simpleFragment = 
    "#version 330 core\n"
    "in vec4 col;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    " FragColor = col;\n"
    "}";
  static const char* WL_TextureVertex = 
    "#version 330 core\n"
    "layout (location = 0) in vec2 position;\n"
    "layout (location = 1) in vec2 texCoord;\n"
    "layout (location = 2) in vec4 col;\n"
    "out vec4 filter;\n"
    "out vec2 uv;\n"
    "void main() {"
    " gl_Position = vec4(position, 0.0, 1.0);\n"
    " uv = texCoord;\n"
    " filter = col;\n"
    "}";
  const char* WL_TextFragment =
    "#version 330 core\n"
    "in vec2 uv;\n"
    "in vec4 filter;\n"
    "out vec4 color;\n"
    "uniform sampler2D atlas;\n"
    "void main() {\n"
    " float alpha = texture(atlas, uv).r;\n"
    " color = vec4(filter.rgb, filter.a * alpha);\n"
    "}";
  const char* WL_TextureFragment =
    "#version 330 core\n"
    "in vec2 uv;\n"
    "in vec4 filter;\n"
    "out vec4 color;\n"
    "uniform sampler2D atlas;\n"
    "void main() {\n"
    " color = texture(atlas, uv) * filter;\n"
    "}";

  class Instance {
    private: 
      GLuint textsh = 0, rectsh = 0, texsh = 0;
      struct texture {
        GLuint id;
        int64_t x;
        int64_t y;
      };
      struct _solid_rect {
        rend::vec2<int64_t> pos = {0, 0};
        rend::vec2<int64_t> size = {10, 10}; 
        rend::vec4<float> color = {1.0f, 1.0f, 1.0f, 1.0f};
      };
      struct _textured_obj {
        rend::vec2<int64_t> pos = {0, 0};
        rend::vec2<int64_t> size = {10, 10}; 
        int64_t texture_id;
        rend::vec4<int64_t> uv;
      };
      std::vector<texture> textures;
      std::array<std::vector<std::variant<_solid_rect, _textured_obj>>, WL_ZORDS> objects;
      struct shader_pack {
        GLuint id = 0;
        GLint status = 0;
      };
      vec2<int64_t> canvas_size = {0, 0};
      GLuint rect_vao = -1, rect_vbo = -1;
      GLuint text_vao = -1, text_vbo = -1;
      shader_pack create_shader(const char* src, GLenum type) {
        shader_pack pack{};
        pack.id = glCreateShader(type);
        glShaderSource(pack.id, 1, &src, NULL);
        glCompileShader(pack.id);
        glGetShaderiv(pack.id, GL_COMPILE_STATUS, &pack.status);
        return pack;
      }
    public:
      Instance() { 
        if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
          throw std::runtime_error("GLAD gl load err");
        }
        // loaded GL
        auto check_shader = [](shader_pack pack) {
          if (!pack.status) 
            throw std::runtime_error("GL shader bad pack");
        };
        auto CompileApp = [](shader_pack vertex, shader_pack fragment) {
          GLuint program = glCreateProgram();

          glAttachShader(program, vertex.id);
          glAttachShader(program, fragment.id);

          glLinkProgram(program);

          GLint success = GL_FALSE;
          glGetProgramiv(program, GL_LINK_STATUS, &success);

          char log[512]{};
          if (!success) {
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            std::cerr << "Shader linking failed:\n" << log << '\n';
            throw std::runtime_error("GL PROGRAM compile err");
          }
          return program;
        };
        auto cleanup = [](shader_pack vertex, shader_pack fragment) {
          glDeleteShader(vertex.id);
          glDeleteShader(fragment.id);
        };

        auto rect1 = create_shader(WL_simpleVertex, GL_VERTEX_SHADER);
        check_shader(rect1);
        auto rect2 = create_shader(WL_simpleFragment, GL_FRAGMENT_SHADER);
        check_shader(rect2);
        auto text1 = create_shader(WL_TextureVertex, GL_VERTEX_SHADER);
        check_shader(text1);
        auto text2 = create_shader(WL_TextFragment, GL_FRAGMENT_SHADER);
        auto text3 = create_shader(WL_TextureFragment, GL_FRAGMENT_SHADER);

        check_shader(text2);
        rectsh = CompileApp(rect1, rect2);
        textsh = CompileApp(text1, text2);
        texsh = CompileApp(text1, text3);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glGenVertexArrays(1, &rect_vao);
        glGenBuffers(1, &rect_vbo);
        glBindVertexArray(rect_vao);
        glBindBuffer(GL_ARRAY_BUFFER, rect_vbo);
        glVertexAttribPointer(
            0,                  // location
            2,                  // x, y
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(float),  // stride
            (void*)0             // offset
            );
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(
            1,                  // location
            4,                  // r,g,b,a
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(float),
            (void*)(2 * sizeof(float))
            );
        glEnableVertexAttribArray(1);
        glGenVertexArrays(1, &text_vao);
        glGenBuffers(1, &text_vbo);
        glBindVertexArray(text_vao);
        glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
        glVertexAttribPointer(
            0,                  // Shader location 0
            2,                  // Read 2 floats
            GL_FLOAT,
            GL_FALSE,
            8 * sizeof(float),  // Skip to next vertex
            (void*)0            // Start at x
            );
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            1,                         // Shader location 1
            2,                         // Read 2 floats
            GL_FLOAT,
            GL_FALSE,
            8 * sizeof(float),         // Same vertex stride
            (void*)(2 * sizeof(float)) // Skip x and y
            );
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(
            2,                         // Shader location 2
            4,                         // Read 4 floats
            GL_FLOAT,
            GL_FALSE,
            8 * sizeof(float),         // Same vertex stride
            (void*)(4 * sizeof(float)) // skip x y u v
            );
        glEnableVertexAttribArray(2);
      }
      void set_canvasSize(vec2<int64_t> size) {canvas_size = size;}
      int64_t uploadTexture(uint8_t* data, int64_t x, int64_t y, texture_format format) {
        if (x <= 0 || y <= 0 || !data) throw std::runtime_error("Texture bad arg");
        GLint internal = 0;
        GLenum format_ac = 0;
        GLuint text = 0;
        switch (format) {
          case texture_format::r8:
            internal = GL_R8;
            format_ac = GL_RED;
            break;
          case texture_format::rg8:
            internal = GL_RG8;
            format_ac = GL_RG;
            break;
          case texture_format::rgb8:
            internal = GL_RGB8;
            format_ac = GL_RGB;
            break;
          case texture_format::rgba8:
            internal = GL_RGBA8;
            format_ac = GL_RGBA;
            break;
          default: 
            /* for unimplemented shit */
            return -1;
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glGenTextures(1, &text);
        glBindTexture(GL_TEXTURE_2D, text);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            internal,
            x,
            y,
            0,
            format_ac,
            GL_UNSIGNED_BYTE,
            data
            );
        textures.push_back({
            text, 
            x,
            y
            });
        return textures.size()-1;
      }
      void schedule_solidrect(ssize_t layer, rend::vec2<int64_t> pos, rend::vec2<int64_t> size, rend::vec4<float> col) {
        if (layer >= WL_ZORDS) return;
        objects[layer].push_back(_solid_rect{pos, size, col});
      }
      void schedule_textured(ssize_t layer, rend::vec2<int64_t> pos, rend::vec2<int64_t> size, int64_t texture_id, rend::vec4<int64_t> uvs) {
        if (layer >= WL_ZORDS) return;
        objects[layer].push_back(_textured_obj{pos, size, texture_id, uvs});
      }
      void clear_obj() {
        for (auto& layer : objects) {
          layer.clear();
        }
      }
      void draw() {
        if (canvas_size[0] <= 0 || canvas_size[1] <= 0) throw std::runtime_error("GL REND BAD CANVASSIZE");
        auto uv = [](vec2<int64_t> pos, vec2<int64_t> size) {
          return vec2<float>{
            (float)pos[0] / (float)size[0],
              (float)pos[1] / (float)size[1]
          };
        };

        auto ndc = [](vec2<int64_t> pos, vec2<int64_t> size) {
          return vec2{(static_cast<float>(pos[0]) / size[0]) * 2.0f - 1.0f, 1.0f - (static_cast<float>(pos[1]) / size[1]) * 2.0f};
        };

        struct solid_vertex {
          float x, y;
          float r, g, b, a;
        };
        struct compiled_textured {
          int64_t id;
          vec4<vec2<float>> uvs;
          vec2<int64_t> pos;
          vec2<int64_t> size;
        };
        struct textured_vertex {
          float x,y;
          float u,v;
          float r, g, b, a;
        };
        for (auto& layer : objects) {
          std::vector<solid_vertex> vertices_d;
          std::vector<compiled_textured> comp_d;
          uint64_t rectctn = 0;

          for (auto& entry : layer) {
            if (std::holds_alternative<_solid_rect>(entry)) {
              rectctn++;
            } else {
              // compile the textured obj 
              //
              auto cmpd = std::get<_textured_obj>(entry);
              texture tex;
              try {
                tex = textures.at(cmpd.texture_id);
              } catch (std::exception& e) {
                throw;
              }
              vec2<int64_t> texv = vec2{tex.x, tex.y};
              auto aa = uv({cmpd.uv[0], cmpd.uv[1]}, texv);
              auto ab = uv({cmpd.uv[0] + cmpd.uv[2], cmpd.uv[1]}, texv);
              auto ac = uv({cmpd.uv[0], cmpd.uv[1] + cmpd.uv[3]}, texv);
              auto ad = uv({
                  cmpd.uv[0] + cmpd.uv[2],
                  cmpd.uv[1] + cmpd.uv[3]
                  }, texv);
              comp_d.push_back({
                  tex.id,
                  {aa, ab, ac, ad},
                  cmpd.pos,
                  cmpd.size
                  });
            }
          }
          vertices_d.reserve(rectctn*6);
          for (auto& entry : layer) {
            // iterate over normal rects
            if (std::holds_alternative<_solid_rect>(entry)) {
              auto rect = std::get<_solid_rect>(entry);
              auto a = ndc(rect.pos, canvas_size);
              auto b = ndc(
                  {rect.pos[0] + rect.size[0], rect.pos[1]},
                  canvas_size
                  );
              auto c = ndc(
                  {rect.pos[0], rect.pos[1] + rect.size[1]},
                  canvas_size
                  );
              auto d = ndc(rect.pos + rect.size, canvas_size);

              const auto& color = rect.color;

              // First triangle.
              vertices_d.push_back({
                  a[0], a[1],
                  color[0], color[1], color[2], color[3]
                  });

              vertices_d.push_back({
                  b[0], b[1],
                  color[0], color[1], color[2], color[3]
                  });

              vertices_d.push_back({
                  c[0], c[1],
                  color[0], color[1], color[2], color[3]
                  });

              // Second triangle.
              vertices_d.push_back({
                  b[0], b[1],
                  color[0], color[1], color[2], color[3]
                  });

              vertices_d.push_back({
                  d[0], d[1],
                  color[0], color[1], color[2], color[3]
                  });

              vertices_d.push_back({
                  c[0], c[1],
                  color[0], color[1], color[2], color[3]
                  });
            }
          }
          if (!vertices_d.empty()) {
            // draw
            glUseProgram(rectsh);
            glBindVertexArray(rect_vao);
            glBindBuffer(GL_ARRAY_BUFFER, rect_vbo);

            glBufferData(
                GL_ARRAY_BUFFER,
                vertices_d.size() * sizeof(solid_vertex),
                vertices_d.data(),
                GL_DYNAMIC_DRAW
                );

            glDrawArrays(
                GL_TRIANGLES,
                0,
                static_cast<GLsizei>(vertices_d.size())
                );          }
            if (!comp_d.empty()) {
              std::vector<textured_vertex> tex_d;
              // reserve
              tex_d.reserve(6); // 6 vertices
                                // prepare
              for (auto& el : comp_d) {
                auto a = ndc(el.pos, canvas_size);
                auto b = ndc(
                    {el.pos[0] + el.size[0], el.pos[1]},
                    canvas_size
                    );
                auto c = ndc(
                    {el.pos[0], el.pos[1] + el.size[1]},
                    canvas_size
                    );
                auto d = ndc(el.pos + el.size, canvas_size);

                // x y u v r g b a
                tex_d.push_back(textured_vertex{a[0], a[1], el.uvs[0][0], el.uvs[0][1], 1.0f, 1.0f, 1.0f, 1.0f});
                tex_d.push_back(textured_vertex{b[0], b[1], el.uvs[1][0], el.uvs[1][1], 1.0f, 1.0f, 1.0f, 1.0f});
                tex_d.push_back(textured_vertex{c[0], c[1], el.uvs[2][0], el.uvs[2][1], 1.0f, 1.0f, 1.0f, 1.0f});
                tex_d.push_back(textured_vertex{b[0], b[1], el.uvs[1][0], el.uvs[1][1], 1.0f, 1.0f, 1.0f, 1.0f});
                tex_d.push_back(textured_vertex{d[0], d[1], el.uvs[3][0], el.uvs[3][1], 1.0f, 1.0f, 1.0f, 1.0f});
                tex_d.push_back(textured_vertex{c[0], c[1], el.uvs[2][0], el.uvs[2][1], 1.0f, 1.0f, 1.0f, 1.0f});
                glUseProgram(texsh);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, el.id);

                glBindVertexArray(text_vao);
                glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
                glBufferData(
                    GL_ARRAY_BUFFER,
                    static_cast<GLsizeiptr>(
                      tex_d.size() * sizeof(textured_vertex)
                      ),
                    tex_d.data(),
                    GL_DYNAMIC_DRAW
                    );

                glDrawArrays(
                    GL_TRIANGLES,
                    0,
                    static_cast<GLsizei>(tex_d.size())
                    );
                tex_d.clear();
              }
              glBindVertexArray(0);
              glUseProgram(0);
            }
        }
      }
  };
}


