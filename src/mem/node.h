#pragma once
#include <sys/types.h>
#include <unordered_map>
#include <vector>
#include <array>
#include <string>


namespace WL_engine::node {
  class stockpile {
    private:
      struct object {
        std::vector<unsigned char*> data;
        bool alive;
      };
      std::unordered_map<std::string, ssize_t> public_nodes;
      std::vector<object> data;
  };
}
