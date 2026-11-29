// ssyscall.h - packet resolver header
// why ssyscall? because packets are like syscalls but worse
// takes in a header, reads it, reads remaining size, then sends to the right handler
// interface: WL_engine::ssyscall::response foo(uint64_t size, const uint8_t* payload);

#pragma once

#include <cstdint>
#include <type_traits>
#include <cstddef>

#define WLSS_PACKET_HEAD 16
constexpr uint64_t WLSS_MAX_PAYLOAD = 2048*1024;

// on payload size higher than defined send a rejection, soft exit and then terminate connection

namespace WL_engine::ssycall {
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
    //   [cmd size - uint32_t] [cmd type - uint16_t] [cmd action - uint16_t] [req id - uint32_t] [reserved - uint32_t] [payload]
    uint32_t size;
    uint32_t id;
    uint16_t type;
    uint16_t action;
    uint32_t DONT_TOUCH_IDIOT = 0;
    uint8_t* payload;
    
  };
  struct response {
    uint32_t size; // 4
    uint32_t id; // 4
    result res; // 2
    uint16_t flagset; // 2
    uint32_t ALSO_DONT_TOUCH = 0; // 4 
    uint8_t* payload; // 8
  };
  static_assert(std::is_standard_layout_v<response>, "[WL engine comp err] invalid response struct align (expected offset of payload: 16 bytes)");
  static_assert(offsetof(response, payload) == 16, "[WL engine comp err] wrong payload pos");
}

/*
 * TODO
 * ! Node mngr
 * ! Generics: lexer module
 * ! Generics: FFI parser
 * ! Renderer abstraction
 * ! Clocks: physics, event, and render clock (aka Vsync)
 */
