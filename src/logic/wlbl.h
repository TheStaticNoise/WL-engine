#pragma once

#include <memory>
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
    any,
    _2d,
    _3d,
    vec2,
    vec4,
    lparen,
    rparen,
    node,
    equ,

  };
  constexpr static auto to_i32 = [](token_t tok) {return static_cast<int32_t>(tok);};
  static std::unordered_map<std::string, int32_t> vocab = {
    {"declare", to_i32(token_t::declare)},
    {"wl_render", to_i32(token_t::render)},
    {"wl_loader", to_i32(token_t::loader)},
    {"wl_map", to_i32(token_t::map)},
    {"any", to_i32(token_t::any)},
    {";", to_i32(token_t::semicol)},
    {",", to_i32(token_t::col)},
    {":", to_i32(token_t::dcol)},
    {".", to_i32(token_t::dot)},
    {"wl_2D", to_i32(token_t::_2d)},
    {"wl_3D", to_i32(token_t::_3d)},
    {"vec2", to_i32(token_t::vec2)},
    {"vec4", to_i32(token_t::vec4)},
    {"(", to_i32(token_t::lparen)},
    {")", to_i32(token_t::rparen)},
    {"node", to_i32(token_t::node)},
    {"=", to_i32(token_t::equ)},
  };
  struct parsed_wlbl {
    std::vector<std::unique_ptr<parsed_wlbl>> child;
  };
}
