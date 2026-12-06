#ifndef TEMPLATEX_CORE_SURFACE_SURFACE_H_
#define TEMPLATEX_CORE_SURFACE_SURFACE_H_

#include <cstdint>
#include <string>
#include <utility>

#include "core/component/component_node.h"
#include "core/state/state_store.h"

namespace templatex {

class Surface final {
 public:
  Surface(std::string id, ComponentNode root) : id_(std::move(id)), root_(std::move(root)) {}

  const std::string& id() const { return id_; }

  uint64_t revision() const { return revision_; }

  const ComponentNode& root() const { return root_; }

  const StateStore& state() const { return state_; }

  StateStore& state() { return state_; }

  void AdvanceRevision() { ++revision_; }

 private:
  std::string id_;
  uint64_t revision_ = 0;
  ComponentNode root_;
  StateStore state_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_SURFACE_SURFACE_H_
