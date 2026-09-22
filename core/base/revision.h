#ifndef TEMPLATEX_CORE_BASE_REVISION_H_
#define TEMPLATEX_CORE_BASE_REVISION_H_

#include <cstdint>

namespace templatex {

using Revision = std::uint64_t;

struct InstanceGeneration final {
  std::uint64_t value = 0;

  friend bool operator==(const InstanceGeneration&, const InstanceGeneration&) = default;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_REVISION_H_
