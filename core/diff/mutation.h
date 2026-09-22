#ifndef TEMPLATEX_CORE_DIFF_MUTATION_H_
#define TEMPLATEX_CORE_DIFF_MUTATION_H_

#include <string>
#include <vector>

#include "core/layout/layout_types.h"

namespace templatex {

enum class MutationType {
  kInsert,
  kUpdate,
  kRemove,
};

struct Mutation final {
  MutationType type = MutationType::kUpdate;
  std::string component_id;
  Rect frame;
};

using MutationBatch = std::vector<Mutation>;

}  // namespace templatex

#endif  // TEMPLATEX_CORE_DIFF_MUTATION_H_
