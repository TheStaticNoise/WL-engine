#include <set>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <unordered_map>
#include <unistd.h>

#define STDIN 0
#define STDOUT 1
namespace WL_engine::sdk {
  ssize_t write_wl(int fd, void* buffer, size_t n) {
    size_t s = n;
    while (s != 0) {
      ssize_t t = write(fd, (char*)buffer + (n - s), s);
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
  size_t read_wl(int fd, void* buffer, size_t n) {
    size_t s = n;
    while (s != 0) {
      int t = read(fd, (char*) buffer + (n - s), s);
      if (t <= 0) {
        if (errno == EAGAIN) continue; 
        if (errno == ENODATA) return n - s;
        return n - s;
      }
      s -= t;
    }
    return n - s;
  };
  enum class result: uint16_t {
    accepted,
    rejected,
    timeout,
    global_event,
    stop_act,
    listened_event
  };
  enum class flags: uint16_t {
    err = 1,
    headless = 2
  };

  template <typename T>
    constexpr flags getf(const T& e) {
      return static_cast<flags>(e);
    }
  template <typename T>
    constexpr T gett(const flags e) {
      return static_cast<T>(e);
    }

  struct request {
    //   [cmd size - uint32_t] [req id - uint32_t] [cmd type - uint16_t] [cmd action - uint16_t] [reserved - uint32_t] [payload start]
    uint32_t size;
    uint32_t id;
    uint16_t type;
    uint16_t action;
    uint32_t DONT_TOUCH_IDIOT = 0; // 16 bytes
                                   // uint8_t* payload; from here payload starts

  };
  struct response {
    uint32_t size; // 4
    uint32_t id; // 4
    result res; // 2
    uint16_t flagset; // 2
    uint32_t ALSO_DONT_TOUCH = 0; // 4 
                                  // uint8_t* payload; // 8 same
  };
  static_assert(offsetof(request, DONT_TOUCH_IDIOT) == 12, "[WL sdk comp err] wrong payload pos");
  static_assert(offsetof(response, ALSO_DONT_TOUCH) == 12, "[WL sdk comp err] wrong payload pos");


  uint32_t idctn = 0;

  std::unordered_map<uint32_t, response> respmap; 
  // -1
  int request_ver() { // returns request id
    // build the request
    request rq;
    rq.size = 0;
    rq.id = idctn;
    rq.type = 0; // meta is always 0
    rq.action = 0; // get ver is also always 0
    if (write_wl(STDOUT_FILENO, &rq, 16)) return -1;
    return idctn++;
  }
  int collect_responses(int* err) {
    // returns the number of responses collected 
    errno = 0; // force errno to 0
    response r;
    *err = 0;
    ssize_t rs = 0, t = 0; // NOT RUST
    int ins = 0;
    while (errno != ENODATA) {
      t = read(STDIN_FILENO, (char*) &r + rs, sizeof(r) - rs);
      if (t <= 0) {if (errno == EAGAIN) continue; if (errno == ENODATA) continue;};
      if (t != sizeof(r) || rs+t != sizeof(r)) {rs += t; continue;}
      // we've got a response
      respmap.insert_or_assign(r.id, r);
      ins++;
      rs = 0;
    }
    if (rs != 0) *err = 1;
    return ins;
  }
}
