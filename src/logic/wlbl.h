#pragma once

#include <unordered_map>
#include "lexer.h"


namespace WL_engine::wlbl {
  enum class token_t: int32_t {
    declare,
    render,
    loader,
    map,
    dot,
    semicol, 
    dcol,
    col,
  };
  constexpr static auto to_i32 = [](token_t tok) {return static_cast<int32_t>(tok);};
  static std::unordered_map<std::string, int32_t> vocab = {
    {"declare", to_i32(token_t::declare)},
    {},
    {},
    {}
  }
}
