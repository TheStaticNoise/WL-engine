#include <array>
#include <sys/types.h>
#include <unordered_map>
#include <string>
#include <exception>
#include <vector>
#include <iostream>
#include <cstdint>
#include "../rend/vecx.h"
namespace WL_engine::lexer {
  enum class kind_t: uint16_t {
    lex_tok,
    identifier,
  };
  struct token {
    int64_t start = 0, end = 0;
    uint32_t id = 0;
    kind_t kind = kind_t::lex_tok;
  };
  struct file_t {
    std::vector<token> tokens;
  };
  enum class ClassifyType : uint8_t { // transpiled using AI from my rust code of another lexer
    None,
    Dot,
    IdentifierChar,
    Number,
    Special,
    Space,
    Quote,
    DQuotes,
    Ignore,
    Newline
  };

  constexpr std::array<ClassifyType, 256> build_table() { // this too
    std::array<ClassifyType, 256> table{};

    for (std::size_t i = 0; i < table.size(); ++i) {
      if ((i >= 'a' && i <= 'z') ||
          (i >= 'A' && i <= 'Z') ||
          i == '#' || i == '@' || i == '$' || i == '_' ||
          i >= 0x80) {
        table[i] = ClassifyType::IdentifierChar;
      }
      else if (i >= '0' && i <= '9')
        table[i] = ClassifyType::Number;
      else {
        switch (i) {
          case '\'' : table[i] = ClassifyType::Quote; break;
          case '"'  : table[i] = ClassifyType::DQuotes; break;
          case '.'  : table[i] = ClassifyType::Dot; break;
          case '\t':
          case '\r': table[i] = ClassifyType::Ignore; break;
          case '\n' : table[i] = ClassifyType::Newline; break;
          case ' '  : table[i] = ClassifyType::Space; break;
          default   : table[i] = ClassifyType::Special; break;
        }
      }
    }

    return table;
  }

  constexpr auto classify_table = build_table();

  file_t lex(std::string_view source, std::unordered_map<std::string, uint32_t>& tokens) {
    file_t file;
    
    auto peek = [&source](ssize_t i) -> char {if (i < source.size()) return source[i]; return '\0';}; 
    auto consume = [](ssize_t& i) {i++; return;};
    auto backward = [](ssize_t& i, ssize_t n) {i-=n; return;};
    auto lookup = [](char ptarget) {return classify_table[ptarget];};
    auto transform = [](ClassifyType x, uint16_t mutationHead) {return (mutationHead & (uint16_t{1} << static_cast<uint8_t>(x))) != 0;};    
    
    std::array<uint16_t, 10> headers = { 
      //     None, Dot, IdentifierChar, Number, Special, Space, Quote, DQuotes, Ignore, Newline
        0, 
        1 << static_cast<uint16_t>(ClassifyType::Number),
        (1 << static_cast<uint16_t>(ClassifyType::Number)) | (1 << static_cast<uint16_t>(ClassifyType::IdentifierChar)),
        1 << static_cast<uint16_t>(ClassifyType::Number) | (1 << static_cast<uint16_t>(ClassifyType::Dot)),
        1 << static_cast<uint16_t>(ClassifyType::Special),
        0,
        0,
        0,
        0,
        0
      };
    ClassifyType x = ClassifyType::None, y = ClassifyType::None;
    std::string collector;
    WL_engine::rend::vec2<int64_t> span = {0, 0};
    for (ssize_t i = 0; i < source.size(); i++) {
      auto c = peek(i);
      y = lookup(c);
      if (c == '\0') break;
      // load mutation head
      uint16_t head = headers[static_cast<ssize_t>(x)];
      if (!transform) {
        // not able to transform
        if 
      }
      consume(i);
    }
    return file;
  }
}
