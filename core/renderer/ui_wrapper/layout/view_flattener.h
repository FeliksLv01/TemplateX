#pragma once

#include <map>
#include <memory>
#include <vector>

#include "core/diff/mutation.h"
#include "core/layout/layout_types.h"
#include "core/renderer/dom/element.h"

namespace templatex::painting {

// Copy-on-write layout records double as immutable paint snapshots.
struct LayoutNode {
  ElementData data;
  std::string parent;
  std::vector<std::string> children;
  uint64_t generation = 0;
  Value::Object props, style;
};
using LayoutNodes = std::map<std::string, std::shared_ptr<const LayoutNode>, std::less<>>;

struct FlattenedNode {
  std::shared_ptr<const LayoutNode> source;
  std::string parent;
  std::vector<std::string> children;
  Rect relative_frame;
};

struct FlattenedTree {
  std::map<std::string, FlattenedNode> nodes;
  std::vector<std::string> preorder;
};

void RecordPaintProperty(LayoutNode& node, const SetProperty& property);
FlattenedTree FlattenViews(const LayoutNodes& nodes, const std::string& root,
                           const LayoutResult& layout);
MutationBatch FlattenedDiff(const FlattenedTree& previous, const FlattenedTree& next);

}  // namespace templatex::painting
