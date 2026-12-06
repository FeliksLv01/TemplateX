#ifndef TEMPLATEX_CORE_DIFF_MUTATION_H_
#define TEMPLATEX_CORE_DIFF_MUTATION_H_

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "core/component/property_catalog.h"

namespace templatex {

struct CreateNode {
  std::string id;
  ComponentType type;
  std::string custom_type;
};

// nullopt explicitly removes a property; Value() is an actual null value.
struct SetProperty {
  std::string id;
  PropertyDomain domain;
  std::string name;
  std::optional<Value> value;
};

struct SetEvent {
  std::string id;
  std::string handle;
};

struct InsertChild {
  std::string parent;
  std::string child;
  size_t index;
};

struct RemoveChild {
  std::string parent;
  std::string child;
};

struct DeleteNode {
  std::string id;
};

struct SetRoot {
  std::string id;
};

// Layout output only. Coordinates are relative to the current parent.
struct SetLayout {
  std::string id;
  float x;
  float y;
  float width;
  float height;
};

struct SetRootSize {
  float width;
  float height;
};

// Every payload owns its values. Operations execute in vector order; detaching
// and reinserting an existing child is a move, not node destruction.
using Mutation = std::variant<CreateNode, SetProperty, SetEvent, InsertChild, RemoveChild,
                              DeleteNode, SetRoot, SetLayout, SetRootSize>;
using MutationBatch = std::vector<Mutation>;

}  // namespace templatex

#endif  // TEMPLATEX_CORE_DIFF_MUTATION_H_
