#pragma once
#include <new>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "../../../external/glad/include/glad/gl.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <exception>

namespace WL_engine::rend::gl {
  const char* WL_simpleVertex = 
    "#version 330 core\n"
    "layout (location = 0) in vec2 posData;\n"
    "layout (location = 1) in vec4 Coldata;\n"
    "out vec4 col;\n"
    "void main() {\n"
    " gl_Position=vec4(posData, 0.0, 1.0);\n"
    " col = Coldata;\n"
    "}";
  const char* WL_simpleFragment = 
    "#version 330 core\n"
    "in vec4 col;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    " FragColor = col;\n"
    "}";
  const char* WL_TextureVertex = 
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
  const char* WL_TextureFragment =
    "#version 330 core\n"
    "in vec2 uv;\n"
    "in vec4 filter;\n"
    "out vec4 color;\n"
    "uniform sampler2D atlas;\n"
    "void main() {\n"
    " float alpha = texture(atlas, uv).r;\n"
    " color = vec4(filter.rgb, filter.a * alpha);\n"
    "}";
  class Instance {
    private: 
      GLuint textsh = 0, rectsh = 0;
      struct texture {
        GLuint id;
        int64_t x;
        int64_t y;
      };
      std::vector<texture> textures;
      struct shader_pack {
        GLuint id = 0;
        GLint status = 0;
      };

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

          GLint success;
          glGetProgramiv(program, GL_LINK_STATUS, &success);

          char log[512]{};
          if (!success) {
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            std::cerr << "Shader compilation failed:\n" << log << '\n';
            throw std::runtime_error("GL PROGRAM compile err");
          }
          return program;
        };
        try {
          auto rect1 = create_shader(WL_simpleVertex, GL_VERTEX_SHADER);
          check_shader(rect1);
          auto rect2 = create_shader(WL_simpleFragment, GL_FRAGMENT_SHADER);
          check_shader(rect2);
          auto text1 = create_shader(WL_TextureVertex, GL_VERTEX_SHADER);
          check_shader(text1);
          auto text2 = create_shader(WL_TextureFragment, GL_FRAGMENT_SHADER);
          check_shader(text2);
          rectsh = CompileApp(rect1, rect2);
          textsh = CompileApp(text1, text2);
        } catch (std::exception& e) {
          throw e;
        }
      }

      enum class texture_format {
        r8,
        rg8,
        rgb8,
        rgba8,
      };

      int64_t uploadTexture(uint8_t* data, int64_t x, int64_t y, texture_format format) {
        GLint internal = 0;
        GLenum format_ac = 0;
        GLuint text;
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
  };
}

