#pragma once

#include "vecx.h"
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#include <exception>
#include <string>
namespace WL_engine::image {
  class Image { // always RGBA
    private:
      int width, height, channels;
      unsigned char* data;
      void img(const char* path) {

        data = stbi_load(
            path,
            &width,
            &height,
            &channels,
            STBI_rgb_alpha
            );

        if (!data) {
          throw std::runtime_error(stbi_failure_reason());
        }
      }

    public:
      struct datapack {
        unsigned char* data;
        int x, y;
      };
      inline Image(std::string path) {
        stbi_set_flip_vertically_on_load(false);
        img(path.c_str());
      };
      inline auto* get_data() {return data;}
      inline rend::vec2<int> size() {return rend::vec2{width, height};}
      inline datapack get_datapack() {return datapack{data, width, height};}
      inline ~Image() {
        stbi_image_free(data);
      }
  };
}
