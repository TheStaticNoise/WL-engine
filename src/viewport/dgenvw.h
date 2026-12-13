#pragma once
#include <cstdint>
#include <iostream>
#include <vector>
#include <unordered_map>
#include "../rend/rend.h"
#include "defines.h"


#include <cstdint>
#include <unordered_map>
#include <vector>
#include <string>
#include <stdexcept>
#include "../rend/vecx.h"

namespace WL_engine::viewport {
  class Map2D {
    private:
      std::vector<defines::palette_entry> palette;
      std::vector<defines::wl2d_obj> map;
      std::unordered_map<std::string, index_t> palette_addr; 
      std::unordered_map<std::string, index_t> map_addr;
      std::vector<defines::Camera2D> Cameras; 
      index_t active_cam = -1;
    public:
      index_t create_palette(const std::string& name, const defines::palette_entry& entry) {
          index_t indx = palette.size();
          palette.push_back(entry);
          palette_addr[name] = indx;
          return indx;
      }
      index_t place_object(const std::string& name, const dim_t& pos, const dim_t& size, const std::string& palette_name) {
          auto it = palette_addr.find(palette_name);
          if (it == palette_addr.end()) {
              throw std::runtime_error("Palette entry not found: " + palette_name);
          }
          defines::wl2d_obj obj;
          obj.pos = pos;
          obj.size = size;
          obj.palette_id = it->second;

          index_t indx = map.size();
          map.push_back(obj);
          map_addr[name] = indx;
          return indx;
      }
      index_t new_cam(const dim_t& pos, const dim_t& size) {
        index_t indx = Cameras.size();
        Cameras.push_back({pos, size});
        return indx;
      }
      
      void set_cam(index_t index) { 
          if (index >= 0 && index < Cameras.size()) {
              active_cam = index; 
          }
      }
      void displace_cam(index_t cam, dim_t disp) {
        if (cam >= 0 && cam < Cameras.size()) {
          Cameras[cam].pos += disp; 
        }
      }

      void render(rend::Instance& instance) {
        if (active_cam < 0 || active_cam >= Cameras.size()) return;
        std::cerr << "render: cam=" << active_cam
          << " size=" << (active_cam >= 0 ? Cameras[active_cam].size : dim_t{})
          << " objs=" << map.size() << '\n';
        auto& cam = Cameras[active_cam];
        
        int64_t cam_left = cam.pos[0];
        int64_t cam_top = cam.pos[1];
        int64_t cam_right = cam_left + cam.size[0];
        int64_t cam_bottom = cam_top + cam.size[1];

        for (auto& obj : map) {
          int64_t obj_right = obj.pos[0] + obj.size[0];
          int64_t obj_bottom = obj.pos[1] + obj.size[1];

          bool is_visible = (obj_right > cam_left && obj.pos[0] < cam_right &&
                             obj_bottom > cam_top && obj.pos[1] < cam_bottom);

          if (!is_visible) continue;

          auto& entry = palette[obj.palette_id];
          
          int64_t screen_x = obj.pos[0] - cam_left;
          int64_t screen_y = obj.pos[1] - cam_top;

          if (entry.texid != -1) {
              instance.schedule_textured(0, {screen_x, screen_y}, obj.size, entry.texid, {0, 0, 1, 1});
          } else {
              instance.drawSolidRect(0, {screen_x, screen_y}, obj.size, entry.col);
          }
        }
        instance.draw();
      }
  };
}
