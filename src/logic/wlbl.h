#pragma once

#include <array>
#include <cstddef>
#include <variant>
#include <memory>
#include <unordered_map>
#include "lexer.h"
#include <iostream>
#include "events.h"
#include "../viewport/defines.h"
#include "../interface/event.h"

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
    place,
  };
  constexpr static auto to_i32 = [](token_t tok) {return static_cast<int32_t>(tok);};
  static std::unordered_map<std::string, uint32_t> vocab = {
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
  struct parsed_map {
    enum class kind {_2d, _3d};
    std::vector<viewport::defines::wl2d_obj> objs;
  };
  struct parsed_wlbl {
    parsed_map map;
    std::vector<std::unique_ptr<parsed_wlbl>> child;
  };
  void wlbl_parse(std::string& source) {
    struct defined {
      enum class type_t {render, loader, map} type;
      int64_t id;
    };
    std::unordered_map<int64_t, int64_t> validated;
    std::vector<defined> def;
    


    WL_engine::lexer::file_t file = WL_engine::lexer::lex(source, vocab);
    std::vector<lexer::token>& tokens = file.tokens;

    auto lc=[&](size_t x,int64_t&col,int64_t&lstart)->int64_t{int64_t l=0;lstart=0;col=0;for(size_t i=0;i<x&&i<source.size();i++){if(source[i]=='\n'){l++;lstart=i;col=0;}else col++;}return l;};
    auto is_end = [&](size_t x) {return x >= tokens.size();};
    std::array<uint32_t, 3> addm = {to_i32(token_t::loader), to_i32(token_t::render), to_i32(token_t::map)};
    for (size_t i; !is_end(i); i++) {
      lexer::token tok = tokens[i];
      if (tok.kind == lexer::kind_t::lex_tok) {
        if (tok.id == to_i32(token_t::declare)) {
            // template: declare TYPE: alias
            i++;
            if (is_end(i)) break;
            tok = tokens[i];
            if (tok.kind != lexer::kind_t::lex_tok) {
              int64_t c = 0, lst = 0;
              int64_t l = lc(i, c, lst);
              std::cerr << "WLBL bad define (Unexpected, unexpected type) at line " << l << " and collumn " << c << "\ntoken: " << source.substr(tok.start, tok.end) << "\n";
              break;
            }
            bool passed = false;
            for (auto& obj : addm) {
              if (tok.id == obj) {passed = true; break;}
            }
            if (!passed) {
              int64_t c = 0, lst = 0;
              int64_t l = lc(i, c, lst);
              std::cerr << "WLBL bad define (Unexpected, unexpected type) at line " << l << " and collumn " << c << "\ntoken: " << source.substr(tok.start, tok.end) << "\n";
              break;
            }
            int32_t defined_type = tok.id - to_i32(token_t::render);
            i++;
            if (is_end(i)) break;
            tok = tokens[i];
            if (tok.id != to_i32(token_t::dcol) || tok.kind != lexer::kind_t::lex_tok) {
              int64_t c = 0, lst = 0;
              int64_t l = lc(i, c, lst);
              std::cerr << "WLBL bad define (Unexpected, unexpected token) at line " << l << " and collumn " << c << "\ntoken: " << source.substr(tok.start, tok.end) << "\n";
              break;
            }
            i++;
            if (is_end(i)) break;
            tok = tokens[i];
            if (tok.kind != lexer::kind_t::identifier) {
              int64_t c = 0, lst = 0;
              int64_t l = lc(i, c, lst);
              std::cerr << "WLBL bad define (Unexpected, unexpected token) at line "  << l << " and collumn " << c << "\ntoken: " << source.substr(tok.start, tok.end) << "\n";
            }
            def.push_back(defined{.type = static_cast<defined::type_t>(defined_type), .id = tok.id});
            validated.insert({tok.id, def.size()-1});
          }
      };
    }
  }
}
