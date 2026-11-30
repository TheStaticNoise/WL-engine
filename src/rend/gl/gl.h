#pragma once
#include <vector>
#include "../../../external/glad/include/glad/gl.h"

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

    public:
      enum class texture_format {
        r8,
        rg8,
        rgb8,
        rgba8,
        srgb8,
        srgb8_alpha8,
        rgba16f
      };
      void uploadTexture(uint8_t* data, int64_t x, int64_t y, texture_format format) {
        GLuint text;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glGenTextures(1, &text);
        glBindTexture(GL_TEXTURE_2D, text);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        switch (format) {
          case texture_format::r8: 
            break;
        }
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_R8,
            x,
            y,
            0,
            GL_RED,
            GL_UNSIGNED_BYTE,
            data
            );
      }
  };
}

