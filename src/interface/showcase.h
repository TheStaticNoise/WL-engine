#pragma once
#include "../viewport/dgenvw.h"
namespace WL_engine::showcase {
  viewport::Map2D gen_map(rend::Instance& rend, int64_t& cam) {
    viewport::Map2D map;
    auto data = rend.get_windata();
    cam = map.new_cam({0, 0}, {data.fx, data.fy});
    map.set_cam(cam);
    map.create_palette("red", {{1.0f, 0.0f, 0.0f, 1.0f}, -1});
    map.create_palette("green", {{0.0f, 1.0f, 0.0f, 1.0f}, -1});
    map.create_palette("blue", {{0.0f, 0.0f, 1.0f, 1.0f}, -1});
    map.create_palette("yellow", {{1.0f, 1.0f, 0.0f, 1.0f}, -1});
    map.create_palette("purple", {{0.5f, 0.0f, 0.5f, 1.0f}, -1});

    std::vector<std::string> colors = {"red", "green", "blue", "yellow", "purple"};

    for (int x = 0; x < 10; x++) {
      for (int y = 0; y < 10; y++) {
        std::string name = "obj_" + std::to_string(x) + "_" + std::to_string(y);
        std::string color = colors[(x + y) % colors.size()];
        map.place_object(name, {x * 150, y * 150}, {100, 100}, color);
      }
    }
    return map;
  }
  void step(viewport::Map2D& map, int64_t cam, rend::vec2<int64_t> disp) {
    std::cerr << "called step!\n";
    map.displace_cam(cam, disp);
  }
}

