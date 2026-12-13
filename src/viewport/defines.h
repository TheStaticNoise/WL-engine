#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include <array>
#include "../rend/vecx.h"

namespace WL_engine::viewport {
  using dim_t = rend::vec2<int64_t>;
  using index_t = int64_t;
  namespace defines {
    struct palette_entry {
      rend::vec4<float> col; // color/tint
      int64_t texid; // if -1 then solid, otherwise color is the filter (aka tint)
    };
    struct wl2d_obj {
      rend::vec2<int64_t> pos;
      rend::vec2<int64_t> size;
      int64_t palette_id;
    };   
    struct Camera2D {
      rend::vec2<int64_t> pos;
      rend::vec2<int64_t> size;
    };
  }
}
