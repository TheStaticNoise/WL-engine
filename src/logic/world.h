#include <cstdint>
#include <vector>
#include "../rend/rend.h"
#include "../rend/vecx.h"
#include <variant>

namespace WL_engine::scene2d {
  struct rect_solid {
    rend::vec2<int64_t> pos;
    rend::vec2<int64_t> size;
    rend::vec4<float> color;
  };
  struct textured {
    rend::vec2<int64_t> pos;
    rend::vec2<int64_t> size;
    rend::vec4<int64_t> uvs;
    int64_t texture_id;
  };
  struct object {
    std::variant<rect_solid, textured> data;
    bool alive = false;
  };
  class world {
    private:
      std::array<std::vector<object>, 8> map; 

    public:
      world();
      world(world &&) = default;
      world(const world &) = default;
      world &operator=(world &&) = default;
      world &operator=(const world &) = default;
      ~world();
      int64_t add_element(std::variant<rect_solid, textured> obj, uint8_t zord) {
        if (zord >= 8) {return -1;}
        map[zord].push_back({obj, true});
        return map[zord].size()-1;
      }
      void delete_el(uint8_t zord, int64_t id) {
        if (zord >= 8) {return;}
        if (id >= map[zord].size()) {return;}
        map[zord][id].alive = false;
      }
      int issue(WL_engine::rend::Instance& rend) {
        uint8_t zord = 0;
        for (auto& header : map) {
          for (auto& obj : header) {
            if (!obj.alive) continue;
            if (std::holds_alternative<rect_solid>(obj.data)) {
              auto rect = std::get<rect_solid>(obj.data);
              rend.drawSolidRect(zord, rect.pos, rect.size, rect.color);
              continue;
            }
            auto tex = std::get<textured>(obj.data);
            rend.schedule_textured(zord, tex.pos, tex.size, tex.texture_id, tex.uvs);
          }
          zord++;
        }
        return 0;
      }
  };
}

