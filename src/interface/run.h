#pragma once
#include <sys/signalfd.h>
#include <thread>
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
#include <cstring>  // for strlen ! obsolete, for memcpy
#include "../connect/pipe.h"
#include "../rend/rend.h"
#include "../mem/node.h"
#include "../logic/events.h"
#include "ssyscall.h"
#include <cctype>
#include <queue>
#include <atomic> // not needed, deletable
#include <mutex>
#include <algorithm>
#include "showcase.h"
#include <limits.h>

#ifndef MAX_PACKETSIZE 
#define MAX_PACKETSIZE UINT16_MAX
#endif


//
//

WL_engine::rend::vec2<int64_t> disp;
namespace WL_engine {
  enum class type: uint8_t {loader, runtime}; // depends on type, if loader then don't restart, othervise restart
  static const int prot_version = 0;
  enum class cmd_type: uint16_t {
    meta, // always 0
    node, 
    rend, 
    scene, 
    events,  
    store,

    CLOSED,
  };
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
      std::mutex childrw;
      std::vector<lifetime> life;
      int collapse_fd = -1;
      int update_fd = -1;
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
retry:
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
            if (errno == EINTR) goto retry;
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
      struct queue_member {
        WL_engine::ssyscall::request req;
        std::vector<unsigned char> payload;
      };
      std::queue<queue_member> action_queue;
      std::mutex action_mutex;
      std::mutex updated_childlist;
      void process_() {
        // d
        events::EventClient cl;

        struct epoll_event event_poll[16];
        auto write_ch =  [](int fd, void* buffer, size_t n) {
          size_t s = n;
          while (s != 0) {
            int t = write(fd, (char*)buffer+(n-s), n-(n-s));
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
        spawn_children(); if (life.empty()) {std::cerr << "startup processes empty!\n"; cl.broadcast(defines::signal(defines::events::abort));}
        int epfd = epoll_create1(EPOLL_CLOEXEC);
        if (epfd < 0) {
          std::cerr << "epoll_create1 err\n";
          cl.broadcast(defines::signal(defines::events::abort));
        }
        struct epoll_event ev = {};
        ev.events = EPOLLIN;
        ev.data.u64 = 0;
        size_t i = 0;
        for (auto& obj : life) {
          ev.data.u64 = i++;
          if (epoll_ctl(epfd, EPOLL_CTL_ADD, obj.port.read, &ev) == -1) {
            perror("epoll_ctl");
            cl.broadcast(defines::signal(defines::events::abort));
          }
        }
        ev.data.u64 = collapse_fd + 4000; // magic num 4k
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, collapse_fd, &ev) == -1) {
          perror("epoll_ctl");
          cl.broadcast(defines::signal(defines::events::abort));
        }

        while (1) {
          // process input
          int proc = epoll_wait(epfd, event_poll, 16, -1); // inf
          if (liferec) {
            close(epfd);
            epfd = epoll_create1(EPOLL_CLOEXEC);
            liferec = false;
            if (epfd < 0) {
              std::cerr << "epoll_create1 err\n";
              return;
            }
            struct epoll_event ev = {};
            ev.events = EPOLLIN; ev.data.u64 = 0;
            size_t i = 0;
            for (auto& obj : life) {
              ev.data.u64 = i++;
              if (epoll_ctl(epfd, EPOLL_CTL_ADD, obj.port.read, &ev) == -1) {
                perror("epoll_ctl");
                return;
              }
            }
            ev.data.u64 = collapse_fd + 4000;
            if (epoll_ctl(epfd, EPOLL_CTL_ADD, collapse_fd, &ev) == -1) {
              perror("epoll_ctl");
              cl.broadcast(defines::signal(defines::events::abort));
            }

            continue; // skip wait
          }

          if (proc == -1) {
            if (errno == EINTR) continue;
            perror("epoll wait"); cl.broadcast(defines::signal(defines::events::abort));
          }
          if (proc) {
            for (int i = 0; i < proc; i++) {
              if (event_poll[i].data.u64 == collapse_fd + 4000) {
                if (event_poll[i].data.u64 == collapse_fd + 4000) {
                  for (auto& obj : life) {
                    if (kill(obj.pid, SIGKILL) == -1 && errno != ESRCH) {
                      perror("kill");
                    }
                  }
                  for (auto& obj : life) {
                    int status;
                    pid_t ret;
                    do {
                      ret = waitpid(obj.pid, &status, 0);
                    } while (ret == -1 && errno == EINTR);
                    if (ret == -1 && errno != ECHILD) {
                      perror("waitpid");
                    }
                  }
                  return;
                }
              }
              WL_engine::ssyscall::request req;
              auto& user = life[event_poll[i].data.u64];
              while (1) {
                int r = read(user.port.read, &req, sizeof(WL_engine::ssyscall::request));
                if (r <= 0) break; 
                while (r != sizeof(WL_engine::ssyscall::request)) {
                  int t = read(user.port.read, (unsigned char*) &req + r, sizeof(WL_engine::ssyscall::request) - r);
                  if (t > 0) {r += t; continue;}
                  if (t == 0) break; 
                  // done stream.
                  if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                  if (errno == ENODATA) break;
                  if (errno == EINTR) continue;
                  if (t < 0) break;
                  r+=t;
                }
                if (r != sizeof(WL_engine::ssyscall::request)) break;
                // we got the header
                if (req.DONT_TOUCH_IDIOT) {
                  // malformed, we do not allow this there
                  WL_engine::ssyscall::response res;
                  res.size = 0;
                  res.flagset = WL_engine::ssyscall::gett<uint16_t>(WL_engine::ssyscall::flags::headless) | WL_engine::ssyscall::gett<uint16_t>(WL_engine::ssyscall::flags::err);
                  res.id = req.id;
                  res.res = WL_engine::ssyscall::result::rejected;
                  write_ch(user.port.client_read, &res, sizeof(typeof(res)));
                  continue;
                }
                if (req.size >= MAX_PACKETSIZE) {
                  // too big
                  WL_engine::ssyscall::response res;
                  res.size = 0;
                  res.flagset = WL_engine::ssyscall::gett<uint16_t>(WL_engine::ssyscall::flags::headless) | WL_engine::ssyscall::gett<uint16_t>(WL_engine::ssyscall::flags::err);
                  res.id = req.id;
                  res.res = WL_engine::ssyscall::result::rejected;
                  write_ch(user.port.client_read, &res, sizeof(typeof(res)));
                  // flush shit
                  // flush exactly what's specified
                  const int buf_bsize = 4096;
                  char* buf = new char[4096]; // not trashing stack with our shit;
                  for (int i = 0; i < req.size;) {
                    int e = read(user.port.read, buf, req.size - i >= 4096 ? 4096 : req.size - i);
                    if (e > 0) {i += e; continue;}
                    if (e == 0) break; 
                    // done stream.
                    if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                    if (errno == ENODATA) break;
                    if (errno == EINTR) continue;
                  }
                  delete[] buf;
                  continue;
                } 
                // passed primary validation
                // parse and drop into queue
                queue_member q;
                q.req = req;
                // spin receiving the payload
                char* buf = new char[req.size];
                int d = 0;
                for (; d != req.size;) {
                  int r = read(user.port.read, buf + d, req.size - d);
                  if (r > 0) {d += r; continue;}
                  if (r == 0) break; 
                  // done stream.
                  if (errno == EAGAIN || errno == EWOULDBLOCK) continue; // spin
                  if (errno == ENODATA) continue; // await
                  if (errno == EINTR) continue;
                }
                if (d != req.size) {
                  delete[] buf;
                  continue;
                }
                q.payload.assign(buf, buf + req.size);
                delete[] buf;
                {
                  std::lock_guard<std::mutex> lock(action_mutex);
                  std::cerr << "queued action from id " << event_poll[i].data.u64 << "!\n";
                  action_queue.push(std::move(q));
                }
              }
            }
          }
        }
        return; // imposible condition
      }
    public:
      run(std::vector<execve_template> startlist) : children(startlist) {signal(SIGPIPE, SIG_IGN);}
      run(run &&) = delete;
      run(const run &) = delete;
      run &operator=(run &&) = delete;
      run &operator=(const run &) = delete;
      ~run() = default; 
      int begin(); // sort of its own main
  };
  int run::begin() {
    WL_engine::events::EventClient cl;
    auto abort_sig = [](ssize_t x) {
      std::cerr << "Abort signal received!\n";
      std::abort();
    };
    cl.subscribe(WL_engine::defines::signal(WL_engine::defines::events::abort), abort_sig);
    cl.subscribe(WL_engine::defines::signal(WL_engine::defines::events::lifearray_recomp), lifetimerec_set);
    WL_engine::rend::Instance render(WL_engine::rend::render_backend::OPENGL, rend::graph::window_config{.handle = "WL game"});
    WL_engine::node::stockpile stack;

    FFI::port port = FFI::new_port();
    collapse_fd = port.client_read; // now when we write to port.write it will be noticed by reader thread and collapse itself.
                                    //std::thread threadd(&WL_engine::runner::run::process_, this);
    disp = {0, 0};
    int64_t cam;
    render.draw();
    render.swap();
    auto map = showcase::gen_map(render, cam);
    render.set_keycall([](GLFWwindow* window, int key, int scancode, int action, int mods) {
        if (action == GLFW_PRESS || action == GLFW_RELEASE || action == GLFW_REPEAT) {
        int64_t val = (action == GLFW_PRESS || action == GLFW_REPEAT) ? 5 : 0;


        switch (key) {
        case GLFW_KEY_W: disp[1] = -val; break;
        case GLFW_KEY_S: disp[1] =  val; break;
        case GLFW_KEY_A: disp[0] = -val; break;
        case GLFW_KEY_D: disp[0] =  val; break;
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, true); break;
        }
        }
        });
    while (!render.should_close()) {
      // render
      render.clear();
      showcase::step(map, cam, disp);
      map.render(render);   // was missing
      disp = {0, 0};
      render.swap();
      glfwWaitEventsTimeout(0.001);
    }  
    return 0;
  }
}

