#include <filesystem>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <cstring>  // for strlen
#include "../connect/pipe.h"
#include "../rend/rend.h"
#include <cctype>

// Engine's entry point
namespace WL_engine {
  enum class type: uint8_t {loader, runtime}; // depends on type, if loader then don't restart, othervise restart

  struct execve_template {
    const char* path;
    char* const* argv;
    char* const* envp;
    type role;
  };
  int spawn_app(execve_template exec, FFI::port port) {
    pid_t pid = fork();

    if (pid < 0) {
      std::cerr << "fork err\n";
      return -1;
    }
    if (pid == 0) {
      // child
      if (FFI::is_err(port)) {
        return -2;
      }
      FFI::bind(port);
      execvpe(exec.path, exec.argv, exec.envp);
      _exit(127);
    }
    return 0;
  }
  int begin(std::vector<execve_template> childs) {
    struct child_instance {
      FFI::port port;
      execve_template data;
    };
    std::vector<child_instance> children;

    for (auto& child : childs) {
      children.emplace_back(child_instance{FFI::new_port(), child});

      if (spawn_app(child, children.back().port)) {
        // not spawned
      }
    }
    return 0;
  }
}

int main(int argc, char* argv[], char* envp[]) {
  std::vector<WL_engine::execve_template> children;
  namespace fs = std::filesystem;
  // look around, aren't you missing something important
  if (!fs::is_regular_file(fs::current_path() / "wlengine.load")) {
    std::cerr << 
      "cannot find the loader file (wlengine.load), please create one and " 
      "populate it\n"
      "example: \n"
      "python3 startup.py loader\n"
      "! warning: the parser parses based on whitespaces, so\n"
      "! the format used expects you to just type a command, but for executing files, without ./\n(P.S. at the end of line, "
      "you write either 'loader' or 'runtime' to indicate the role of the command)\n";
    return -1;
  }
  std::fstream file;
  file.open(fs::current_path() / "wlengine.load", std::ios::in);
  if (!file.is_open()) {
    std::cerr <<
      "error opening file!\n";
    return -1;
  }
  std::string line; 
  while (std::getline(file, line)) {
    // Process each line
    std::cout << line << '\n';
    std::vector<std::string> words;
    std::string temp;
    if (line.empty()) continue;
    for (char c : line) {
      if (isspace(c)) { 
        if (temp.empty()) continue;
        words.push_back(temp);
        temp.clear();
        continue;
      }
      temp+=c;
    }
    if (!temp.empty()) {
      words.push_back(temp);
    }
    if (words.empty()) continue;
    WL_engine::type role = WL_engine::type::loader; 
    bool has_suffix = false;
    if (words.back() == "loader" || words.back() == "runtime") {
      if (words.back() == "runtime") role=WL_engine::type::runtime; 
      has_suffix = true;
    }
    if (words.size() == 1 && has_suffix) {
      std::cerr << "Malformed loader config!\nPlease add a command before the suffix!\n";
      return -1;
    }
    char* path = new char[words[0].size()+1];
    ssize_t argc = words.size() - has_suffix; // false = 0, true = 1
    char** args = new char*[argc + 1];
    args[0] = path;
    for (int i = 1; i < argc; i++) {
      args[i] = new char[words[i].size()+1];
      std::memcpy(args[i], words[i].data(), words[i].size()+1);
    } 
    args[argc] = nullptr;
    std::memcpy(path, words[0].data(), words[0].size()+1);
    children.push_back(WL_engine::execve_template{
        .path = path,
        .argv = args,
        .envp = envp,
        .role = role,
        });
  }
  WL_engine::begin(children);
  WL_engine::rend::Instance render(WL_engine::rend::render_backend::OPENGL, {});
  // auto tex_id = render.load_img("src/test_assets/placeholder.png");
  while (!render.should_close()) {
    render.clear();
    
    render.draw();
    render.swap();
    glfwWaitEventsTimeout(0.1);
  } 
  return 0;
}
