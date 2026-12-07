#pragma once
#include <sys/types.h>
#include <unordered_map>
#include <vector>
#include <array>
#include <string>
#include <cstring>

namespace WL_engine::node {
  struct object {
    unsigned char* data = nullptr;
    bool alive = false;
  };

  class stockpile {
    private:
      //std::unordered_map<std::string, ssize_t> public_nodes;
      std::vector<object> data;
    public:
      stockpile() = default;
      stockpile(const stockpile&) = delete;
      stockpile& operator=(const stockpile&) = delete;
      ssize_t publish(unsigned char* m, ssize_t mem) {
        unsigned char* memptr = new unsigned char[mem];
        std::memcpy(memptr, m, mem);
        data.push_back({memptr, true});
        return data.size() -1;
      } 
      object get_data(ssize_t id) {
        if (id < 0 || id >= data.size()) {
          return {nullptr, false};
        }
        return data[id];
      }
      void kill(ssize_t id) {
        if (id < 0 || id >= data.size()) {
          return;
        }
        delete[] data[id].data;
        data[id].data = nullptr;
        data[id].alive = false;
      }
      ~stockpile() {
        for (auto& obj : data) {
          delete[] obj.data;
          obj.data = nullptr;
          obj.alive = false;
        }
      }
  };
}
