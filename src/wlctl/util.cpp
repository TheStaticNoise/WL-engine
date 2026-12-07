#include <cstdlib>
#include <filesystem>
#include <nlohmann/json_fwd.hpp>
#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;
using json = nlohmann::json;

int main() {
  // one liner to check $HOME
  char* home = std::getenv("HOME"); if (home == nullptr) {std::cerr << "cannot find HOME env var\n"; return -1;}

  fs::path config_dir = fs::path(home) / ".config" / "wlctl";
  if (!fs::exists(config_dir)) { // won't fail most prob, expected linux;
    if (!fs::is_directory(config_dir)) {
      fs::remove(config_dir); 
    }
    fs::create_directory(config_dir);
  }
  int versions_fd = -1;
  auto versions = config_dir/"versions.json";
  if (!fs::is_regular_file(versions)) {
    if (fs::exists(versions)) {
      fs::remove(versions);
    }
  }
  versions_fd = open(versions.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0644);
  if (versions_fd < 0) {
    std::cerr << "Cannot create file!\n";
    return -1;
  } 
  FILE* file = fdopen(dup(versions_fd), "r");
  if (file == nullptr) {
    std::cerr << "FILE wrapper engine!\n";
    return -1;
  }
  try {
    json versions = json::parse(file);
  } catch (const json::parse_error& e) {
    std::cerr << "JSON parse error: " << e.what() <<
                "| at byte: " << e.byte << '\n';
    return -1;
  }
  
  fclose(file);
}
