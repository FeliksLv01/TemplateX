#ifndef TEMPLATEX_CORE_BASE_STRING_ENUM_H_
#define TEMPLATEX_CORE_BASE_STRING_ENUM_H_

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <type_traits>

namespace templatex {

// Specialize with `static constexpr std::array<std::string_view, N> kNames`.
// Enumerators must be contiguous from zero and listed in declaration order.
template <class E>
struct EnumNames;

template <class E>
concept NamedEnum = std::is_enum_v<E> && requires { EnumNames<E>::kNames; };

template <NamedEnum E>
constexpr std::string_view EnumName(E value) {
  const auto& names = EnumNames<E>::kNames;
  const auto index = static_cast<size_t>(value);
  if (index >= names.size()) {
    return {};
  }
  return names[index];
}

template <NamedEnum E>
constexpr std::optional<E> ParseEnum(std::string_view text) {
  const auto& names = EnumNames<E>::kNames;
  for (size_t index = 0; index < names.size(); ++index) {
    if (names[index] == text) {
      return static_cast<E>(index);
    }
  }
  return std::nullopt;
}

}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_STRING_ENUM_H_
