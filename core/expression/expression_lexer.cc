#include <algorithm>
#include <cmath>

#include "core/base/parse_utils.h"
#include "core/expression/expression_internal.h"

namespace templatex::expression_internal {

[[noreturn]] void Fail(std::string message, size_t line, size_t column) {
  throw Failure{std::move(message) + " at " + std::to_string(line) + ":" + std::to_string(column)};
}

// Reject overlong UTF-8, surrogate scalars and out-of-range code points.
size_t Scalars(std::string_view text) {
  size_t count = 0;
  for (size_t i = 0; i < text.size(); ++count) {
    unsigned char c = text[i++];
    if (c < 128) {
      continue;
    }
    size_t n = c >= 0xc2 && c <= 0xdf   ? 1
               : c >= 0xe0 && c <= 0xef ? 2
               : c >= 0xf0 && c <= 0xf4 ? 3
                                        : 0;
    if (!n || i + n > text.size()) {
      Fail("UnicodeError: invalid UTF-8");
    }
    unsigned cp = c & ((1u << (6 - n)) - 1);
    for (size_t j = 0; j < n; ++j) {
      unsigned char next = text[i++];
      if ((next & 0xc0) != 0x80) {
        Fail("UnicodeError: invalid continuation");
      }
      cp = (cp << 6) | (next & 63);
    }
    if (cp < (n == 1   ? 128u
              : n == 2 ? 2048u
                       : 65536u) ||
        cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
      Fail("UnicodeError: invalid scalar");
    }
  }
  return count;
}

static void AppendScalar(std::string& out, unsigned cp) {
  if (cp < 128) {
    out += static_cast<char>(cp);
  } else if (cp < 2048) {
    out += static_cast<char>(0xc0 | cp >> 6);
    out += static_cast<char>(0x80 | (cp & 63));
  } else if (cp < 65536) {
    out += static_cast<char>(0xe0 | cp >> 12);
    out += static_cast<char>(0x80 | ((cp >> 6) & 63));
    out += static_cast<char>(0x80 | (cp & 63));
  } else {
    out += static_cast<char>(0xf0 | cp >> 18);
    out += static_cast<char>(0x80 | ((cp >> 12) & 63));
    out += static_cast<char>(0x80 | ((cp >> 6) & 63));
    out += static_cast<char>(0x80 | (cp & 63));
  }
}

std::string Decode(std::string_view s) {
  std::string out;
  auto hex = [&](size_t pos) {
    unsigned cp = 0;
    if (pos + 4 > s.size() - 1) {
      Fail("UnicodeError: incomplete escape");
    }
    for (size_t j = pos; j < pos + 4; ++j) {
      char c = s[j];
      unsigned v = c >= '0' && c <= '9'   ? c - '0'
                   : c >= 'a' && c <= 'f' ? c - 'a' + 10
                   : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                          : 16;
      if (v == 16) {
        Fail("UnicodeError: invalid escape");
      }
      cp = cp * 16 + v;
    }
    return cp;
  };
  for (size_t i = 1; i + 1 < s.size(); ++i) {
    char c = s[i];
    if (c != '\\') {
      out += c;
      continue;
    }
    c = s[++i];
    switch (c) {
      case 'n':
        out += '\n';
        break;
      case 'r':
        out += '\r';
        break;
      case 't':
        out += '\t';
        break;
      case 'b':
        out += '\b';
        break;
      case 'f':
        out += '\f';
        break;
      case 'u': {
        unsigned cp = hex(i + 1);
        i += 4;
        if (cp >= 0xd800 && cp <= 0xdbff) {
          if (i + 6 >= s.size() || s[i + 1] != '\\' || s[i + 2] != 'u') {
            Fail("UnicodeError: unpaired surrogate");
          }
          unsigned low = hex(i + 3);
          if (low < 0xdc00 || low > 0xdfff) {
            Fail("UnicodeError: unpaired surrogate");
          }
          cp = 0x10000 + ((cp - 0xd800) << 10) + low - 0xdc00;
          i += 6;
        } else if (cp >= 0xdc00 && cp <= 0xdfff) {
          Fail("UnicodeError: unpaired surrogate");
        }
        AppendScalar(out, cp);
        break;
      }
      default:
        out += c;
    }
  }
  Scalars(out);
  return out;
}

void NumberPolicy(double n) {
  if (!std::isfinite(n)) {
    Fail("ArithmeticError: non-finite number");
  }
  if (!IsSafeNumber(n)) {
    Fail("ArithmeticError: unsafe integer");
  }
}

static bool Digit(char c) { return c >= '0' && c <= '9'; }

static bool Letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

static bool HexDigit(char c) {
  return Digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

std::vector<Token> Tokenize(std::string_view source, const ExpressionLimits& limits) {
  if (source.starts_with("\xef\xbb\xbf")) {
    source.remove_prefix(3);
  }
  std::vector<Token> tokens;
  size_t line = 1;
  size_t column = 0;
  size_t pos = 0;
  auto at = [&](size_t index) { return index < source.size() ? source[index] : '\0'; };
  while (pos < source.size()) {
    size_t start = pos;
    char c = source[pos++];
    if (c == '\n') {
      ++line;
      column = 0;
      continue;
    }
    if (c == ' ' || c == '\t' || c == '\r') {
      ++column;
      continue;
    }
    TokenKind kind = TokenKind::Symbol;
    if (Letter(c)) {
      while (Letter(at(pos)) || Digit(at(pos))) {
        ++pos;
      }
      auto id = source.substr(start, pos - start);
      kind = id == "true" || id == "false" || id == "null" ? TokenKind::Keyword
                                                           : TokenKind::Identifier;
    } else if (Digit(c)) {
      kind = TokenKind::Number;
      if (c != '0') {
        while (Digit(at(pos))) {
          ++pos;
        }
      }
      if (at(pos) == '.' && Digit(at(pos + 1))) {
        ++pos;
        while (Digit(at(pos))) {
          ++pos;
        }
      }
      if (at(pos) == 'e' || at(pos) == 'E') {
        size_t exp = pos + 1;
        if (at(exp) == '-' || at(exp) == '+') {
          ++exp;
        }
        if (Digit(at(exp))) {
          pos = exp + 1;
          while (Digit(at(pos))) {
            ++pos;
          }
        }
      }
    } else if (c == '"' || c == '\'') {
      kind = TokenKind::String;
      while (at(pos) != c) {
        if (static_cast<unsigned char>(at(pos)) < 32) {
          Fail("SyntaxError", line, column);
        }
        if (source[pos++] != '\\') {
          continue;
        }
        char escape = at(pos++);
        if (escape == 'u') {
          for (int i = 0; i < 4; ++i) {
            if (!HexDigit(at(pos++))) {
              Fail("SyntaxError", line, column);
            }
          }
        } else if (std::string_view("\"'\\/bfnrt").find(escape) == std::string_view::npos) {
          Fail("SyntaxError", line, column);
        }
      }
      ++pos;
    } else {
      auto pair = source.substr(start, 2);
      if (pair == "??" || pair == "?." || pair == "||" || pair == "&&" || pair == "==" ||
          pair == "!=" || pair == "<=" || pair == ">=") {
        ++pos;
      } else if (std::string_view("?:<>+-*/%!.[()]{},").find(c) == std::string_view::npos) {
        Fail("SyntaxError", line, column);
      }
    }
    auto text = source.substr(start, pos - start);
    tokens.push_back({kind, text, line, column});
    column += kind == TokenKind::String ? Scalars(text) : text.size();
  }
  tokens.push_back({TokenKind::End, {}, line, column});
  if (tokens.size() > limits.tokens) {
    Fail("BudgetError: tokens");
  }
  size_t nesting = 0;
  for (const auto& token : tokens) {
    auto s = token.text;
    if ((s == "(" || s == "[" || s == "{") && ++nesting > limits.depth) {
      Fail("BudgetError: parser nesting");
    }
    if ((s == ")" || s == "]" || s == "}") && nesting) {
      --nesting;
    }
  }
  return tokens;
}

double NumberLiteral(const Token& token) {
  const auto text = token.text;
  if (text.size() <= 15 && std::all_of(text.begin(), text.end(), Digit)) {
    uint64_t integer = 0;
    for (char digit : text) {
      integer = 10 * integer + (digit - '0');
    }
    return static_cast<double>(integer);
  }
  // The numeric contract limits a positive exponent even on a zero mantissa.
  const size_t exponent = text.find_first_of("eE");
  if (exponent != text.npos && text[exponent + 1] != '-' &&
      text.substr(0, exponent).find_first_not_of("0.") == text.npos) {
    size_t decimal = text.find('.');
    size_t limit = 308 + (decimal == text.npos ? 0 : exponent - decimal - 1);
    size_t value = 0;
    for (char c : text.substr(exponent + 1)) {
      if (c == '+') {
        continue;
      }
      value = value * 10 + (c - '0');
      if (value > limit) {
        Fail("ArithmeticError: invalid number", token.line, token.column);
      }
    }
    return 0;
  }
  const auto value = ParseDouble(text);
  if (!value) {
    Fail("ArithmeticError: invalid number", token.line, token.column);
  }
  NumberPolicy(*value);
  return *value;
}

}  // namespace templatex::expression_internal
