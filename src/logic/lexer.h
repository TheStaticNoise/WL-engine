#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace WL_engine::lexer {
  enum class kind_t: uint16_t {
    lex_tok,
    identifier,
    number,
    special,
    unknown,   // bytes that belong to no class (control chars)
  };
  struct token {
    int64_t start = 0, end = 0; // [start, end) byte offsets into source
    uint32_t id = 0;
    kind_t kind = kind_t::lex_tok;
  };
  struct file_t {
    std::vector<token> tokens;
  };
  enum class ClassifyType : uint8_t {
    None,
    Dot,
    IdentifierChar,
    Number,
    Special,
    Space,
    Quote,
    DQuotes,
    Ignore,
    Newline,
    Delimiter // ( ) [ ] { } , ; : always a single-byte token
  };

  constexpr std::array<ClassifyType, 256> build_table() {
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
          case '\r' : table[i] = ClassifyType::Ignore; break;
          case '\n' : table[i] = ClassifyType::Newline; break;
          case ' '  : table[i] = ClassifyType::Space; break;
          case '(': case ')':
          case '[': case ']':
          case '{': case '}':
          case ',': case ';':
                      table[i] = ClassifyType::Delimiter; break;
          default   : table[i] = (i < 0x20 || i == 0x7F) ? ClassifyType::None
                      : ClassifyType::Special; break;
        }
      }
    }
    return table;
  }

  constexpr auto classify_table = build_table();

  constexpr uint16_t bit(ClassifyType t) { return uint16_t{1} << static_cast<uint8_t>(t); }

  // headers[start_class] = mask of classes that may continue a token started by that class
  constexpr std::array<uint16_t, 11> headers = {
    /* None           */ 0,
    /* Dot            */ bit(ClassifyType::Number),
    /* IdentifierChar */ uint16_t(bit(ClassifyType::Number) | bit(ClassifyType::IdentifierChar)),
    /* Number         */ uint16_t(bit(ClassifyType::Number) | bit(ClassifyType::Dot)),
    /* Special        */ bit(ClassifyType::Special), // a run of specials is one combo token
    /* Space          */ 0,
    /* Quote          */ 0,
    /* DQuotes        */ 0,
    /* Ignore         */ 0,
    /* Newline        */ 0,
    /* Delimiter      */ 0, // never merges, so "()" is "(" then ")"
  };

  inline file_t lex(std::string_view source, std::unordered_map<std::string, uint32_t>& tokens) {
    file_t file;
    const std::size_t n = source.size();

    auto class_at = [&](std::size_t i) {
      return classify_table[static_cast<uint8_t>(source[i])];
    };

    auto can_extend = [](ClassifyType from, ClassifyType to) {
      return (headers[static_cast<uint8_t>(from)] & bit(to)) != 0;
    };

    auto emit = [&](std::size_t s, std::size_t e, kind_t kind) {
      auto it = tokens.find(std::string(source.substr(s, e - s)));

      if (it == tokens.end()) {
        const uint32_t id = static_cast<uint32_t>(tokens.size());
        it = tokens.emplace(
            std::string(source.substr(s, e - s)), id
            ).first;
      }
      file.tokens.push_back({
          static_cast<int64_t>(s),
          static_cast<int64_t>(e),
          it->second,
          kind
          });
    };
    std::size_t i = 0;
    while (i < n) {
      const std::size_t start = i;
      const ClassifyType x = class_at(i);
      ++i;
      switch (x) {
        case ClassifyType::Space:
        case ClassifyType::Ignore:
          continue;
        case ClassifyType::Newline:
          emit(start, i, kind_t::lex_tok);
          continue;
        case ClassifyType::None:
          emit(start, i, kind_t::unknown);
          continue;
        case ClassifyType::Delimiter:
          emit(start, i, kind_t::special);
          continue;
        case ClassifyType::Quote:
        case ClassifyType::DQuotes: {
                                      const char q = source[start];
                                      while (i < n) {
                                        const char c = source[i];
                                        if (c == '\\' && i + 1 < n) {
                                          i += 2;
                                          continue;
                                        }
                                        ++i;
                                        if (c == q) break;
                                      }
                                      emit(start, i, kind_t::lex_tok);
                                      continue;
                                    }
        default: {
                   while (i < n && can_extend(x, class_at(i))) ++i;
                   kind_t kind;
                   switch (x) {
                     case ClassifyType::IdentifierChar:
                       kind = kind_t::identifier;
                       break;

                     case ClassifyType::Number:
                       kind = kind_t::number;
                       break;

                     case ClassifyType::Dot:
                       kind = (i - start > 1)
                         ? kind_t::number
                         : kind_t::special;
                       break;

                     default:
                       kind = kind_t::special;
                       break;
                   }
                   emit(start, i, kind);
                 }
      }
    }
    return file;
  };
}
