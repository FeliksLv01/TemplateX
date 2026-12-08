#ifndef TEMPLATEX_CORE_BASE_PARSE_UTILS_H_
#define TEMPLATEX_CORE_BASE_PARSE_UTILS_H_

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string_view>

namespace templatex {
[[nodiscard]] inline bool IsSafeNumber(double value) {
  return std::isfinite(value) &&
         (std::trunc(value) != value || std::abs(value) <= 9007199254740991.0);
}

[[nodiscard]] constexpr bool IsValidHexColor(std::string_view text) {
  return (text.size() == 7 || text.size() == 9) && text.front() == '#' &&
         text.find_first_not_of("0123456789abcdefABCDEF", 1) == text.npos;
}

// Parse a decimal literal in the classic locale, including underflow to signed zero.
// An integer significand plus exponent lets strtod work with any locale's decimal point.
[[nodiscard]] inline std::optional<double> ParseDouble(std::string_view text) {
  // Every binary64 rounding midpoint has fewer than 800 significant decimal digits.
  // One extra nonzero digit preserves which side of a midpoint a longer input occupies.
  constexpr size_t kDigits = 800;
  char buffer[kDigits + 32];
  char* out = buffer;
  auto take = [&](char c) {
    if (!text.starts_with(c)) {
      return false;
    }
    text.remove_prefix(1);
    return true;
  };
  if (take('-')) {
    *out++ = '-';
  } else {
    take('+');
  }
  char* digits = out;
  bool point = false, seen = false, sticky = false;
  long long scale = 0;
  while (!text.empty()) {
    if (!point && take('.')) {
      point = true;
      continue;
    }
    const char c = text.front();
    if (c < '0' || c > '9') {
      break;
    }
    text.remove_prefix(1);
    seen = true;
    if (point) {
      --scale;
    }
    if (digits == out && c == '0') {
      continue;
    }
    if (out - digits < static_cast<long long>(kDigits)) {
      *out++ = c;
    } else {
      ++scale;
      sticky |= c != '0';
    }
  }
  if (!seen) {
    return std::nullopt;
  }
  if (take('e') || take('E')) {
    const bool negative = take('-');
    if (!negative) {
      take('+');
    }
    if (text.empty()) {
      return std::nullopt;
    }
    long long exponent = 0;
    // Once larger than the significand's scale plus the binary64 range, only the sign matters.
    const long long limit = std::abs(scale) + 2000;
    for (char c : text) {
      if (c < '0' || c > '9') {
        return std::nullopt;
      }
      if (exponent < limit) {
        exponent = exponent * 10 + (c - '0');
      }
    }
    scale += negative ? -exponent : exponent;
  } else if (!text.empty()) {
    return std::nullopt;
  }
  if (out == digits) {
    return digits == buffer ? 0.0 : -0.0;
  }
  if (sticky) {
    *out++ = '1';
    --scale;
  }
  *out++ = 'e';
  *std::to_chars(out, buffer + sizeof(buffer) - 1, scale).ptr = '\0';
  const double result = std::strtod(buffer, nullptr);
  return std::isfinite(result) ? std::optional(result) : std::nullopt;
}
}  // namespace templatex
#endif  // TEMPLATEX_CORE_BASE_PARSE_UTILS_H_
