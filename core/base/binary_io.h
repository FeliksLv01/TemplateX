#ifndef TEMPLATEX_CORE_BASE_BINARY_IO_H_
#define TEMPLATEX_CORE_BASE_BINARY_IO_H_

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace templatex::wire {
inline void Require(bool condition, const char* error) {
  if (!condition) {
    throw std::invalid_argument(error);
  }
}

struct Writer {
  std::string bytes;

  void Put(uint64_t value, unsigned width) {
    for (unsigned i = 0; i < width; ++i, value >>= 8) {
      bytes.push_back(static_cast<char>(value));
    }
    Require(!value, "TXB integer overflow");
  }

  void Var(uint32_t value) {
    while (value >= 128) {
      Put(128 | (value & 127), 1);
      value >>= 7;
    }
    Put(value, 1);
  }

  void Text(std::string_view s) {
    Var(s.size());
    bytes.append(s);
  }
};

struct Reader {
  std::string_view bytes;

  std::string_view Take(size_t n) {
    Require(n <= bytes.size(), "truncated binary record");
    auto prefix = bytes.substr(0, n);
    bytes.remove_prefix(n);
    return prefix;
  }

  uint64_t Get(unsigned width) {
    uint64_t value = 0;
    auto field = Take(width);
    for (unsigned i = 0; i < width; ++i) {
      value |= uint64_t(static_cast<unsigned char>(field[i])) << (8 * i);
    }
    return value;
  }

  uint32_t Var() {
    uint32_t value = 0;
    for (int shift = 0; shift <= 28; shift += 7) {
      uint32_t byte = Get(1);
      Require(shift < 28 || byte < 16, "invalid binary integer");
      value |= (byte & 127) << shift;
      if (byte < 128) {
        return value;
      }
    }
    throw std::invalid_argument("invalid binary integer");
  }

  std::string_view Text() { return Take(Var()); }

  void End() const { Require(bytes.empty(), "trailing binary records"); }
};
}  // namespace templatex::wire

#endif  // TEMPLATEX_CORE_BASE_BINARY_IO_H_
