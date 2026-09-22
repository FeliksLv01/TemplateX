#ifndef TEMPLATEX_CORE_STATE_STATE_STORE_H_
#define TEMPLATEX_CORE_STATE_STATE_STORE_H_

#include <string_view>

#include "core/base/revision.h"
#include "core/value/value.h"

namespace templatex {

class StateStore final {
 public:
  Revision revision() const { return revision_; }
  const Value& root() const { return root_; }

  void Replace(Value root);
  const Value* ReadTopLevel(std::string_view key) const;

 private:
  Revision revision_ = 0;
  Value root_{Value::Object{}};
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_STATE_STATE_STORE_H_
