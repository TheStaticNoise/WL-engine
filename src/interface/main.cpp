#include <iostream>
#include <fstream>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <cstring>  // for strlen
#include "../connect/pipe.h"

namespace WL_engine {
  struct config {
    uint64_t minram = 0;
    uint64_t fps_scope = 0;
    uint64_t frame = 0;
  };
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
  int begin(config cfg, std::vector<execve_template> childs) {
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
  WL_engine::config cfg = {
    0, 0, 0
  }; 
  std::vector<WL_engine::execve_template> children;
  char* python_argv[] = {
    (char*)"python3",
    (char*)"src.py",
    nullptr
  };
  children.push_back(WL_engine::execve_template{
      "python3", 
      python_argv,
      envp,
      WL_engine::type::runtime
      });
  WL_engine::begin(cfg, children);
  return 0;
}
