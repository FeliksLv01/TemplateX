#include <algorithm>
#include <cassert>
#include <map>
#include <memory>
#include <type_traits>

#include "core/renderer/renderer.h"
#include "core/renderer/template_assembler.h"

using namespace templatex;

namespace {

class RecordingRenderer final : public Renderer {
 public:
  struct Node {
    ComponentType type;
    std::string custom;
    std::string parent;
    std::string event;
    Value::Object props;
    Value::Object style;
    std::vector<std::string> children;
    size_t creation;
  };

  std::map<std::string, std::unique_ptr<Node>> nodes;
  std::string root;
  size_t creates = 0;
  size_t deletes = 0;

  Status Apply(const RenderBatch& batch) override {
    for (const auto& mutation : batch.mutations) {
      std::visit(
          [&](const auto& op) {
            using T = std::decay_t<decltype(op)>;
            if constexpr (std::is_same_v<T, CreateNode>) {
              assert(!nodes.contains(op.id));
              auto node = std::make_unique<Node>();
              node->type = op.type;
              node->custom = op.custom_type;
              node->creation = ++creates;
              nodes.emplace(op.id, std::move(node));
            } else if constexpr (std::is_same_v<T, SetProperty>) {
              auto& values = op.domain == PropertyDomain::kProps ? nodes.at(op.id)->props
                                                                 : nodes.at(op.id)->style;
              if (op.value) {
                values.insert_or_assign(op.name, *op.value);
              } else {
                values.erase(op.name);
              }
            } else if constexpr (std::is_same_v<T, SetEvent>) {
              nodes.at(op.id)->event = op.handle;
            } else if constexpr (std::is_same_v<T, RemoveChild>) {
              auto& parent = *nodes.at(op.parent);
              auto& child = *nodes.at(op.child);
              assert(child.parent == op.parent);
              auto found = std::find(parent.children.begin(), parent.children.end(), op.child);
              assert(found != parent.children.end());
              parent.children.erase(found);
              child.parent.clear();
            } else if constexpr (std::is_same_v<T, InsertChild>) {
              auto& parent = *nodes.at(op.parent);
              auto& child = *nodes.at(op.child);
              assert(child.parent.empty() && op.index <= parent.children.size());
              parent.children.insert(parent.children.begin() + op.index, op.child);
              child.parent = op.parent;
            } else if constexpr (std::is_same_v<T, DeleteNode>) {
              assert(nodes.at(op.id)->children.empty() && nodes.at(op.id)->parent.empty());
              nodes.erase(op.id);
              ++deletes;
              if (root == op.id) {
                root.clear();
              }
            } else if constexpr (std::is_same_v<T, SetRoot>) {
              root = op.id;
            }
          },
          mutation);
    }
    return Status::Ok();
  }

  void Matches(const Element& node) const {
    const auto& recorded = *nodes.at(node.id);
    assert(recorded.type == node.type && recorded.custom == node.custom_type &&
           recorded.event == node.action);
    assert(recorded.props == node.Props() && recorded.style == node.Style());
    assert(recorded.parent == (node.parent ? node.parent->id : std::string()));
    assert(recorded.children.size() == node.children.size());
    for (size_t i = 0; i < node.children.size(); ++i) {
      assert(recorded.children[i] == node.children[i]->id);
      Matches(*node.children[i]);
    }
  }
};

std::shared_ptr<Element> Node(std::string id, std::vector<std::shared_ptr<Element>> children = {}) {
  auto node = std::make_shared<Element>();
  node->id = std::move(id);
  node->children = std::move(children);
  return node;
}

}  // namespace

int main() {
  TemplateAssembler instance;
  const char* input =
      R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"image","type":"Image","props":{"url":"${data.url}"},"style":{"height":20}},{"id":"button","type":"Button","props":{"text":"go","disabled":"${data.disabled}"},"events":{"press":{"action":"set","params":{"url":"event"}}}}]}},"data":{"url":"a","disabled":false}})";
  assert(instance.Load(input) == "{}");
  RecordingRenderer renderer;
#ifndef TEMPLATEX_NO_YOGA
  LayoutContext layout;
#endif
  auto apply = [&](const MutationBatch& batch) {
    assert(renderer.Apply({batch}).ok());
    renderer.Matches(*instance.FindElement(renderer.root));
#ifndef TEMPLATEX_NO_YOGA
    assert(layout.Apply(batch).ok());
    assert(layout.Render(300, nullptr, nullptr, 1).find("error") == std::string::npos);
#endif
  };
  auto mount = instance.TakeMutations();
  size_t last_create = 0;
  size_t first_insert = mount.size();
  for (size_t i = 0; i < mount.size(); ++i) {
    if (std::holds_alternative<CreateNode>(mount[i])) {
      last_create = i;
    }
    if (std::holds_alternative<InsertChild>(mount[i])) {
      first_insert = std::min(first_insert, i);
    }
  }
  assert(last_create < first_insert);
  apply(mount);
  assert(renderer.creates == 3 && renderer.deletes == 0 && instance.TakeMutations().empty());
  auto* image = renderer.nodes.at("image").get();
  const auto count = instance.NodeStatistics().mutations;
  assert(instance.UpdateData(R"({"url":"b"})") == "{}");
  auto debug = instance.RenderTree();
  assert(debug.find("b") != std::string::npos);
  auto paint = instance.TakeMutations();
  assert(paint.size() == 1);
  auto* property = std::get_if<SetProperty>(&paint.front());
  assert(property && property->id == "image" && property->name == "url" &&
         property->domain == PropertyDomain::kProps && property->value == Value(std::string("b")));
#ifndef TEMPLATEX_NO_YOGA
  auto preparations = layout.prepared_layout_nodes;
#endif
  apply(paint);
  assert(instance.NodeStatistics().mutations == count + 1 &&
         renderer.nodes.at("image").get() == image);
#ifndef TEMPLATEX_NO_YOGA
  assert(layout.prepared_layout_nodes == preparations);
  // A late invalid operation rejects the whole batch, including earlier edits.
  auto before = layout.Render(300, nullptr, nullptr, 1);
  assert(
      !layout
           .Apply({SetProperty{"image", PropertyDomain::kProps, "url", Value(std::string("bad"))},
                   InsertChild{"missing", "image", 0}})
           .ok());
  assert(layout.Render(300, nullptr, nullptr, 1) == before);
  assert(!layout.Apply(mount).ok());  // duplicate create never reapplies a mount
  assert(layout.Render(300, nullptr, nullptr, 1) == before);
#endif
  assert(instance.UpdateData(R"({"url":"b"})") == "{}" && instance.TakeMutations().empty());
  assert(instance.UpdateData(R"({"disabled":true})") == "{}");
  apply(instance.TakeMutations());
  assert(instance.UpdateData(R"({"url":"c"})") == "{}");
  assert(instance.UpdateData(R"({"url":"d"})") == "{}");
  auto accumulated = instance.TakeMutations();
  assert(accumulated.size() == 2);
  apply(accumulated);
  assert(instance.UpdateData(R"({"url":42})") != "{}" && instance.TakeMutations().empty());

  TemplateAssembler scoped;
  assert(scoped.RegisterComponent(R"({"name":"Badge","props":{"label":"string"}})") == "{}");
  assert(
      scoped.Load(
          R"({"template":{"components":{"Label":{"props":{"label":"string"},"root":{"id":"text","type":"Text","props":{"text":"${props.label}"},"style":{"height":20}}}},"root":{"id":"root","type":"Column","children":[{"id":"composite","type":"Component","component":"Label","props":{"label":"${data.useA ? data.a : data.b}"}},{"id":"custom","type":"Badge","props":{"label":"${data.custom}"},"style":{"height":20}}]}},"data":{"useA":true,"a":"A","b":"B","custom":"one","unused":0}})") ==
      "{}");
  scoped.TakeMutations();
  auto evaluations = scoped.BindingEvaluations();
  auto reused = scoped.NodeStatistics().reused;
  assert(scoped.UpdateData(R"({"unused":1,"b":"B2"})") == "{}");
  assert(scoped.BindingEvaluations() == evaluations && scoped.TakeMutations().empty());
  assert(scoped.NodeStatistics().reused == reused);  // No structural candidate.
  assert(scoped.UpdateData(R"({"custom":"two"})") == "{}");
  assert(scoped.BindingEvaluations() == evaluations + 1 &&
         scoped.NodeStatistics().reused == reused);
  auto custom_update = scoped.TakeMutations();
  assert(custom_update.size() == 1 && std::get<SetProperty>(custom_update[0]).id == "custom");
  assert(scoped.UpdateData(R"({"custom":42})") != "{}" && scoped.TakeMutations().empty());
  assert(scoped.FindElement("custom")->custom_props.at("label") == Value(std::string("two")));
  evaluations = scoped.BindingEvaluations();
  assert(scoped.UpdateData(R"({"useA":false})") == "{}");
  assert(scoped.BindingEvaluations() ==
         evaluations + 2);  // Component input + dependent leaf, not the custom sibling.
  assert(scoped.FindElement("composite/text")->text == "B2");
  scoped.TakeMutations();
  evaluations = scoped.BindingEvaluations();
  assert(scoped.UpdateData(R"({"a":"A2"})") == "{}");
  assert(scoped.BindingEvaluations() == evaluations && scoped.TakeMutations().empty());
  assert(scoped.UpdateData(R"({"b":"B3"})") == "{}");
  assert(scoped.FindElement("composite/text")->text == "B3");

  ElementManager manager;
  assert(manager.Apply(Node("root", {Node("a", {Node("leaf")}), Node("b")})).ok());
  RecordingRenderer tree;
#ifndef TEMPLATEX_NO_YOGA
  LayoutContext tree_layout;
#endif
  auto flush = [&] {
    auto batch = manager.TakeMutations();
    assert(tree.Apply({batch}).ok());
    if (manager.root()) {
      assert(tree.root == manager.root()->id);
      tree.Matches(*manager.root());
    } else {
      assert(tree.nodes.empty());
    }
#ifndef TEMPLATEX_NO_YOGA
    assert(tree_layout.Apply(batch).ok());
    if (manager.root())
      assert(tree_layout.Render(300, nullptr, nullptr, 1).find("error") == std::string::npos);
#endif
    return batch;
  };
  flush();
  auto leaf_creation = tree.nodes.at("leaf")->creation;
  auto candidate = Node("root", {Node("b", {Node("leaf")}), Node("a")});
  assert(manager.Apply(candidate).ok());
  auto moves = flush();
  assert(!moves.empty() && tree.creates == 4 && tree.deletes == 0 &&
         tree.nodes.at("leaf")->creation == leaf_creation);
  assert(manager.Apply(Node("b", {Node("root", {Node("a")}), Node("leaf")})).ok());
  flush();
  assert(tree.creates == 4 && tree.deletes == 0);
  // Removing then recreating the same ID before one flush preserves both ops.
  assert(manager.Apply(Node("b", {Node("root", {Node("a")})})).ok());
  assert(manager.Apply(Node("b", {Node("root", {Node("a")}), Node("leaf")})).ok());
  flush();
  assert(tree.creates == 5 && tree.deletes == 1 &&
         tree.nodes.at("leaf")->creation != leaf_creation);
  auto data = static_cast<const ElementData&>(*manager.Find("leaf"));
  data.layout.width = 50;
  assert(manager.UpdateResolvedData("leaf", data).ok());
  flush();
  data.layout.width.reset();
  assert(manager.UpdateResolvedData("leaf", data).ok());
  auto cleared = flush();
  assert(cleared.size() == 1 && !std::get<SetProperty>(cleared[0]).value);
  auto changed_type = Node("b");
  changed_type->type = ComponentType::kImage;
  assert(manager.Apply(changed_type).ok());
  flush();
  assert(tree.nodes.size() == 1 && tree.nodes.at("b")->type == ComponentType::kImage);
  assert(manager.Apply(nullptr).ok());
  flush();
  // null is a typed custom value, never a deletion sentinel.
  ElementData custom;
  custom.type = ComponentType::kCustom;
  assert(custom.ApplyProperty(PropertyDomain::kProps, "value", Value()).ok());
  assert(custom.custom_props.at("value").is_null());
  assert(custom.ApplyProperty(PropertyDomain::kProps, "value", std::nullopt).ok());
  assert(!custom.custom_props.contains("value"));
#ifndef TEMPLATEX_NO_YOGA
  TemplateAssembler measured_list;
  assert(
      measured_list.Load(
          R"({"template":{"root":{"id":"list","type":"List","props":{"items":"${data.items}"},"template":{"id":"label","type":"Text","props":{"text":"${item.text}"}}}},"data":{"items":[{"id":"a","text":"A"},{"id":"b","text":"B"}]}})") ==
      "{}");
  LayoutContext measured_layout;
  std::map<std::string, int> measurements;
  auto measure = [](void* context, const char* input, float, int, float, int, float* w, float* h) {
    ++(*static_cast<std::map<std::string, int>*>(context))[input];
    *w = 50;
    *h = 20;
  };
  assert(measured_list.PrepareRender(300)(measure, &measurements, measured_layout).find("error") ==
         std::string::npos);
  auto original_measurements = measurements;
  assert(measured_list.UpdateData(R"({"items":[{"id":"b","text":"B"}]})") == "{}");
  assert(measured_list.UpdateData(R"({"items":[{"id":"a","text":"A"},{"id":"b","text":"B"}]})") ==
         "{}");
  assert(measured_list.PrepareRender(300)(measure, &measurements, measured_layout).find("error") ==
         std::string::npos);
  for (const auto& [input, calls] : original_measurements) {
    if (input.find("\"A\"") != std::string::npos) {
      assert(measurements.at(input) > calls);
    } else {
      assert(measurements.at(input) == calls);
    }
  }
#endif
}
