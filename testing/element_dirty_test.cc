#include <cassert>

#include "core/renderer/dom/element_manager.h"

using namespace templatex;

namespace {
std::shared_ptr<Element> Node(std::string id, ComponentType type = ComponentType::kView,
                              std::vector<std::shared_ptr<Element>> children = {}) {
  auto node = std::make_shared<Element>();
  node->id = std::move(id);
  node->type = type;
  node->children = std::move(children);
  return node;
}
}  // namespace

int main() {
  ElementManager manager;
  assert(manager
             .Apply(Node(
                 "root", ComponentType::kColumn,
                 {Node("left", ComponentType::kView, {Node("text", ComponentType::kText)}),
                  Node("right", ComponentType::kView, {Node("image", ComponentType::kImage)})}))
             .ok());
  auto* root = manager.Find("root");
  auto* left = manager.Find("left");
  auto* right = manager.Find("right");
  auto* text = manager.Find("text");
  auto* image = manager.Find("image");
  assert(root->NeedsLayout());
  manager.ClearDirty();
  auto data = static_cast<const ElementData&>(*image);
  data.url = "asset://next";
  image->UpdateResolvedData(data);
  assert(image->IsDirty(UpdateScope::kPaint));
  assert(!image->NeedsLayout() && !right->NeedsLayout() && !root->NeedsLayout());
  auto paint_copy = image->Clone();
  assert(paint_copy->IsDirty(UpdateScope::kPaint) && !paint_copy->NeedsLayout());
  manager.ClearDirty();
  image->UpdateResolvedData(data);
  assert(!image->IsDirty(UpdateScope::kPaint));
  data = *text;
  data.text = "new";
  text->UpdateResolvedData(data);
  assert(text->IsDirty(UpdateScope::kMeasure) && text->IsDirty(UpdateScope::kPaint));
  assert(text->NeedsLayout() && left->NeedsLayout() && root->NeedsLayout());
  assert(!right->NeedsLayout() && !left->IsDirty(UpdateScope::kMeasure));
  manager.ClearDirty();
  data.font_size = 18;
  text->UpdateResolvedData(data);
  assert(text->IsDirty(UpdateScope::kMeasure) && root->NeedsLayout());
  manager.ClearDirty();
  data.layout.width = 120;
  text->UpdateResolvedData(data);
  assert(text->IsDirty(UpdateScope::kLayout) && root->NeedsLayout());
  assert(!text->IsDirty(UpdateScope::kPaint));
  manager.ClearDirty();
  data.layout.width.reset();
  text->UpdateResolvedData(data);
  assert(text->IsDirty(UpdateScope::kLayout) && root->NeedsLayout());

  // Equivalent structural candidates must not force a layout just because
  // composition/list expansion ran. A move dirties both old and new ancestry.
  manager.ClearDirty();
  assert(manager.Apply(root->Clone()).ok());
  assert(!root->NeedsLayout());
  auto clean_copy = root->Clone();
  assert(!clean_copy->NeedsLayout() && !clean_copy->IsDirty(UpdateScope::kStructure));
  auto candidate = root->Clone();
  auto moved = candidate->children[0]->children[0];
  candidate->children[0]->children.clear();
  candidate->children[1]->children.push_back(moved);
  assert(manager.Apply(candidate).ok());
  assert(text->parent == right && left->NeedsLayout() && right->NeedsLayout() &&
         root->NeedsLayout());
  assert(left->IsDirty(UpdateScope::kStructure) && right->IsDirty(UpdateScope::kStructure));
  manager.ClearDirty();
  auto invalid = root->Clone();
  invalid->children.push_back(Node("image"));
  assert(!manager.Apply(invalid).ok());
  assert(!root->NeedsLayout());
  candidate = root->Clone();
  candidate->children[1]->children.pop_back();
  assert(manager.Apply(candidate).ok());
  assert(!manager.Find("text") && right->NeedsLayout() && root->NeedsLayout());
  manager.ClearDirty();
  candidate = root->Clone();
  candidate->children[1]->children[0]->type = ComponentType::kButton;
  assert(manager.Apply(candidate).ok());
  assert(manager.Find("image") != image && root->NeedsLayout());
  // Inverting ancestry must never walk a transient parent-pointer cycle.
  manager.ClearDirty();
  candidate =
      Node("right", ComponentType::kView, {Node("root", ComponentType::kColumn, {Node("left")})});
  assert(manager.Apply(candidate).ok());
  assert(manager.root().get() == right && right->NeedsLayout());

  Element button;
  button.type = ComponentType::kButton;
  button.ClearDirty();
  data = button;
  data.disabled = true;
  data.action = "handle";
  button.UpdateResolvedData(data);
  assert(button.IsDirty(UpdateScope::kEvent) && button.IsDirty(UpdateScope::kPaint) &&
         !button.NeedsLayout());
  button.ClearDirty();
  data = button;
  data.action = "other";
  button.UpdateResolvedData(data);
  assert(button.IsDirty(UpdateScope::kEvent) && !button.IsDirty(UpdateScope::kPaint) &&
         !button.NeedsLayout());
  Element custom;
  custom.type = ComponentType::kCustom;
  custom.ClearDirty();
  data = custom;
  data.custom_props.emplace("label", Value(std::string("new")));
  custom.UpdateResolvedData(data);
  assert(custom.IsDirty(UpdateScope::kPaint) && !custom.NeedsLayout());
}
