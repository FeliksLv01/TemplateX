#ifndef TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_VIEW_FLATTENER_H_
#define TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_VIEW_FLATTENER_H_

#include <map>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "core/diff/mutation.h"
#include "core/layout/layout_types.h"
#include "core/renderer/dom/element.h"

namespace templatex::painting {

// Copy-on-write layout records double as immutable paint snapshots.
struct LayoutNode {
  std::string id;
  ElementData data;
  std::string parent;
  std::vector<std::string> children;
  uint64_t generation = 0;
  Value::Object props;
  Value::Object style;
};

using LayoutNodes = std::map<std::string, std::shared_ptr<const LayoutNode>, std::less<>>;

inline constexpr size_t kNoParent = SIZE_MAX;

struct FlattenedNode {
  std::shared_ptr<const LayoutNode> source;
  size_t parent;
  size_t sibling_index;
  std::vector<size_t> children;
  Rect relative_frame;
};

struct FlattenedTree {
  std::vector<FlattenedNode> nodes;  // Preorder.
  // Keys borrow immutable IDs from the retained sources above.
  std::unordered_map<std::string_view, size_t> indices;
};

void RecordPaintProperty(LayoutNode& node, const SetProperty& property,
                         const PropertyDefinition* definition);
FlattenedTree FlattenViews(const LayoutNodes& nodes, const std::string& root,
                           const LayoutResult& layout);
MutationBatch FlattenedDiff(const FlattenedTree& previous, const FlattenedTree& next);

}  // namespace templatex::painting

#endif  // TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_VIEW_FLATTENER_H_
