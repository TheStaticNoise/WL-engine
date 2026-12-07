#pragma once
#include "event.h"
#include <cerrno>
#include <filesystem>
#include <sys/types.h>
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
#include "../mem/node.h"
#include "../logic/events.h"
#include "ssyscall.h"
#include <cctype>
#include <algorithm>
#include <limits.h>

#ifndef MAX_PACKETSIZE 
#define MAX_PACKETSIZE UINT16_MAX
#endif

namespace WL_engine {
  enum class type: uint8_t {loader, runtime}; // depends on type, if loader then don't restart, othervise restart

  struct execve_template {
    const char* path;
    char* const* argv;
    char* const* envp;
    type role;
  };
}

namespace WL_engine::runner {
  struct lifetime {
    execve_template data;
    pid_t pid;
    FFI::port port;
    bool dead = false;
  };
  bool liferec = false;
  void lifetimerec_set(ssize_t sig) {liferec = true;}
  class run {
    private:
      std::vector<execve_template> children;
      std::vector<lifetime> life;
      int spawn_child(execve_template obj, FFI::port ports) {
        pid_t pid = fork();
        if (pid < 0) {
          std::cerr << "fork err\n";
          return -1;
        }
        // if child
        if (pid == 0) {
          FFI::bind(ports);
          execvpe(obj.path, obj.argv, obj.envp);
          std::cerr << "FAILED EXECVPE\n";
          _exit(127);
        }
        return pid;
      }
      int spawn_children() {
        for (auto& obj : children) {
          auto ports = FFI::new_port();
          if (FFI::is_err(ports)) {
            // similar to a person throwing up
            std::cerr << "failed child port creation!\n";
            std::abort();
          }
          pid_t pid = spawn_child(obj, ports);
          if (pid < 0) std::abort();
          life.push_back({obj, pid, ports});
        }
        return 0;
      }
      int check_children() {
        bool changed = 0;
        for (auto& obj : life) {
          int st;
          pid_t r = waitpid(obj.pid, &st, WNOHANG);
          if (r == obj.pid) {
            // dead, exited
            if (obj.data.role == WL_engine::type::runtime) {
              FFI::terminate(obj.port);
              auto ports = FFI::new_port();
              if (FFI::is_err(ports)) {
                // similar to a person throwing up
                std::cerr << "failed child port creation!\n";
                std::abort();
              }

              pid_t pid = spawn_child(obj.data, ports);
              if (pid < 0) std::abort();
              obj.pid = pid;
              obj.port = ports;
            } else { // loader dead
              obj.dead = true;
              changed = true;
            }
          } else if (r == -1) {
            obj.dead = true;
            changed = true;
            continue; // already reaped
          } // if doesn't hit then its still running
        }
        life.erase(std::remove_if(life.begin(), life.end(), [](auto& o){ return o.dead; }), life.end());
        if (changed) {
          WL_engine::events::EventClient cl;
          cl.broadcast(WL_engine::defines::signal(WL_engine::defines::events::lifearray_recomp));
        }
        return 0;
      }
    public:
      run(std::vector<execve_template> startlist) : children(startlist) {signal(SIGPIPE, SIG_IGN);}
      run(run &&) = default;
      run(const run &) = default;
      run &operator=(run &&) = default;
      run &operator=(const run &) = default;
      ~run() = default; 
      int begin(); // sort of its own main
  };
  int run::begin() {
    WL_engine::events::EventClient cl;
    cl.subscribe(WL_engine::defines::signal(WL_engine::defines::events::lifearray_recomp), lifetimerec_set);
    WL_engine::rend::Instance render(WL_engine::rend::render_backend::OPENGL, rend::graph::window_config{.handle = "WL game"});
    WL_engine::node::stockpile stack;
    spawn_children(); if (life.empty()) {std::cerr << "startup processes empty!\n"; return -1;}
    int epfd = epoll_create1(EPOLL_CLOEXEC);
    if (epfd < 0) {
      std::cerr << "epoll_create1 err\n";
      return -1;
    }
    struct epoll_event ev = { .events = EPOLLIN, .data.u64 = 0};
    size_t i = 0;
    for (auto& obj : life) {
      ev.data.u64 = i;
      if (epoll_ctl(epfd, EPOLL_CTL_ADD, obj.port.read, &ev) == -1) {
        perror("epoll_ctl");
        return -1;
      }
    }
    struct epoll_event event_poll[16];
    auto write_ch =  [](int fd, void* buffer, size_t n) {
      size_t s = n;
      while (s != 0) {
        int t = write(fd, buffer+(n-s), n-(n-s));
        if (t <= 0) {
          if (errno == EAGAIN) continue; 
          if (t == 0) {
            return -1;
          }
          return t;
        }
        s -= t;
      }
      return 0;
    };
    while (!render.should_close()) {
      // process input
      int proc = epoll_wait(epfd, event_poll, 1, 1);
      if (proc == -1) {
        if (errno == EINTR) continue;
        perror("epoll wait"); return -1;
      }
      if (proc) {
        WL_engine::ssycall::request req;
        auto& user = life[event_poll[0].data.u64];
        read(life[event_poll[0].data.u64].port.read, &req, sizeof(WL_engine::ssycall::request));
        // we got the header
        if (req.DONT_TOUCH_IDIOT) {
          // malformed, we do not allow this there
          WL_engine::ssycall::response res;
          res.size = 0;
          res.flagset = WL_engine::ssycall::gett<uint16_t>(WL_engine::ssycall::flags::headless) | WL_engine::ssycall::gett<uint16_t>(WL_engine::ssycall::flags::err);
          res.id = req.id;
          res.res = WL_engine::ssycall::result::rejected;
          write_ch(user.port.client_read, &res, sizeof(typeof(res)));
        }
        if (req.size >= MAX_PACKETSIZE) {
          // too big
          WL_engine::ssycall::response res;
          res.size = 0;
          res.flagset = WL_engine::ssycall::gett<uint16_t>(WL_engine::ssycall::flags::headless) | WL_engine::ssycall::gett<uint16_t>(WL_engine::ssycall::flags::err);
          res.id = req.id;
          res.res = WL_engine::ssycall::result::rejected;
          write_ch(user.port.client_read, &res, sizeof(typeof(res)));
          // flush shit
          char buf[4096];

          for (;;) {
            ssize_t n = read(user.port.read, buf, sizeof(buf));
            if (n > 0)
              continue; // Discard
            if (n == -1 && errno == EINTR)
              continue;
            if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))
              break; // Pipe is empty
            if (n == 0)
              break; // Writer closed
            perror("read");
            break;
          }
        }
        // passed primary validation
        switch (req.type) {
          
        }
      }
      // render
      render.clear();   
      render.draw();
      render.swap();
      // buffertime gap 
      if (liferec) {
        close(epfd);
        epfd = epoll_create1(EPOLL_CLOEXEC);
        liferec = false;
        if (epfd < 0) {
          std::cerr << "epoll_create1 err\n";
          return -1;
        }
        struct epoll_event ev = { .events = EPOLLIN, .data.u64 = 0};
        size_t i = 0;
        for (auto& obj : life) {
          ev.data.u64 = i++;
          if (epoll_ctl(epfd, EPOLL_CTL_ADD, obj.port.read, &ev) == -1) {
            perror("epoll_ctl");
            return -1;
          }
        }
        continue; // skip wait
      }
      glfwWaitEventsTimeout(0.001);
    }  
    return 0;
  }
}

