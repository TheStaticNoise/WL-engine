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
  WL_engine::begin(children);
  WL_engine::rend::Instance render(WL_engine::rend::render_backend::OPENGL, {});
  auto tex_id = render.load_img("src/test_assets/placeholder.png");
  while (!render.should_close()) {
    render.clear();
    render.drawSolidRect(0, {10, 10}, {100, 100}, {1.0f, 1.0f, 1.0f, 1.0f});
    render.schedule_textured(0, {10, 120}, {100, 100}, tex_id, {0, 0, 64, 64});
    render.draw();
    render.swap();
    glfwWaitEventsTimeout(0.1);
  } 
  return 0;
}
