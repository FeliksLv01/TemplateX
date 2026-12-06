#include <cassert>

#include "core/renderer/dom/element_manager.h"
#include "core/renderer/template_assembler.h"

using namespace templatex;

namespace {

std::shared_ptr<Element> Node(std::string id, std::vector<std::shared_ptr<Element>> children = {}) {
  auto node = std::make_shared<Element>();
  node->id = std::move(id);
  node->children = std::move(children);
  return node;
}

}  // namespace

int main() {
  // shared_ptr keeps a child alive, not its non-owning parent. Teardown must
  // leave retained nodes usable without walking freed ancestors.
  std::shared_ptr<Element> retained;
  std::weak_ptr<Element> released_root;
  {
    ElementManager owner;
    assert(owner.Apply(Node("owner", {Node("retained")})).ok());
    released_root = owner.root();
    retained = owner.root()->children.front();
    assert(retained->parent == owner.root().get());
  }
  assert(released_root.expired() && retained->parent == nullptr);
  retained->ClearDirty();
  retained->MarkDirty(UpdateScope::kLayout);
  assert(retained->NeedsLayout());
  {
    auto owner = Node("clone-owner", {Node("middle", {Node("leaf")})});
    auto copy = owner->Clone();
    retained = copy->children.front()->children.front();
    released_root = copy;
  }
  assert(released_root.expired() && retained->parent == nullptr);
  retained->MarkDirty(UpdateScope::kStructure);
  // An obsolete reference in another tree must not clear a newer parent link.
  auto current_parent = Node("current", {retained});
  retained->parent = current_parent.get();
  {
    auto obsolete_parent = Node("obsolete", {retained});
  }
  assert(retained->parent == current_parent.get());
  current_parent.reset();
  assert(retained->parent == nullptr);

  ElementManager manager;
  assert(manager.Apply(Node("root", {Node("a", {Node("leaf")}), Node("b")})).ok());
  auto* a = manager.Find("a");
  auto* b = manager.Find("b");
  auto* leaf = manager.Find("leaf");
  assert(leaf->parent == a);
  assert(manager.Apply(Node("root", {Node("b", {Node("leaf")}), Node("a")})).ok());
  assert(manager.Find("a") == a && manager.Find("b") == b && manager.Find("leaf") == leaf);
  assert(leaf->parent == b && a->children.empty());
  assert(manager.root()->children.front().get() == b);
  assert(manager.statistics().created == 4 && manager.statistics().removed == 0);
  auto clone = manager.root()->Clone();
  assert(clone.get() != manager.root().get());
  assert(clone->children.front()->parent == clone.get());
  assert(clone->children.front()->children.front().get() != leaf);
  assert(!manager.Apply(Node("bad", {Node("duplicate"), Node("duplicate")})).ok());
  assert(manager.Find("leaf") == leaf && leaf->parent == b);
  assert(!manager.Apply(manager.root()).ok());
  // Reparent a former root below its former descendant; no ownership cycle.
  assert(manager.Apply(Node("b", {Node("root", {Node("a")}), Node("leaf")})).ok());
  assert(manager.root().get() == b && b->parent == nullptr);
  assert(manager.Find("root")->parent == b && leaf->parent == b);
  auto replacement = Node("b");
  replacement->type = ComponentType::kText;
  assert(manager.Apply(replacement).ok());
  assert(manager.statistics().created == 5 && manager.statistics().removed == 4);
  assert(manager.Find("leaf") == nullptr && manager.root()->type == ComponentType::kText);
  assert(manager.Apply(nullptr).ok() && !manager.root());
  assert(manager.statistics().removed == 5);
  auto custom_a = Node("custom");
  custom_a->type = ComponentType::kCustom;
  custom_a->custom_type = "A";
  auto custom_b = Node("custom");
  custom_b->type = ComponentType::kCustom;
  custom_b->custom_type = "B";
  assert(manager.Apply(custom_a).ok());
  assert(manager.Apply(custom_b).ok());
  assert(manager.Find("custom") == custom_b.get());
  assert(manager.Find("custom") != custom_a.get());

  TemplateAssembler instance;
  const char* input =
      R"({"template":{"root":{"id":"list","type":"List","props":{"items":"${data.items}"},"template":{"id":"button","type":"Button","props":{"text":"${item.label}"},"events":{"press":{"action":"set","params":{"selected":"${item.id}"}}}}}},"data":{"items":[{"id":"a","label":"A"},{"id":"b","label":"B"}]}})";
  assert(instance.Load(input) == "{}");
  auto* first = instance.FindElement("list/a/button");
  auto* second = instance.FindElement("list/b/button");
  auto first_handle = first->action;
  assert(instance.NodeStatistics().created == 3);
  assert(instance.UpdateData(R"({"items":[{"id":"b","label":"B2"},{"id":"a","label":"A2"}]})") ==
         "{}");
  assert(instance.FindElement("list/a/button") == first && first->text == "A2");
  assert(instance.FindElement("list/b/button") == second && second->text == "B2");
  assert(instance.FindElement("list")->children.front().get() == second);
  assert(first->action == first_handle && instance.Dispatch(first_handle) == "{}");
  assert(instance.NodeStatistics().created == 3 && instance.NodeStatistics().removed == 0);
  auto stable = instance.RenderTree();
  assert(instance.UpdateData(R"({"items":[{"id":"b","label":"valid"},{"id":"a","label":12}]})") !=
         "{}");
  assert(instance.RenderTree() == stable && instance.FindElement("list/a/button") == first);
  assert(instance.UpdateData(R"({"items":[{"id":"b","label":"B"}]})") == "{}");
  assert(instance.FindElement("list/a/button") == nullptr);
  assert(instance.Dispatch(first_handle) != "{}");
  assert(instance.UpdateData(R"({"items":[{"id":"a","label":"new"},{"id":"b","label":"B"}]})") ==
         "{}");
  assert(instance.FindElement("list/a/button")->action != first_handle);
  assert(instance.Dispatch(first_handle) != "{}");
  assert(instance.NodeStatistics().created == 4 && instance.NodeStatistics().removed == 1);

  TemplateAssembler composed;
  assert(
      composed.Load(
          R"({"template":{"components":{"Label":{"props":{"value":"string"},"root":{"id":"text","type":"Text","props":{"text":"${props.value}"},"style":{"height":20}}}},"root":{"id":"instance","type":"Component","component":"Label","props":{"value":"${data.value}"}}},"data":{"value":"before"}})") ==
      "{}");
  auto* text = composed.FindElement("instance/text");
  assert(composed.UpdateData(R"({"value":"after"})") == "{}");
  assert(composed.FindElement("instance/text") == text && text->text == "after");
  assert(composed.NodeStatistics().created == 1);

  TemplateAssembler reloaded;
  assert(
      reloaded.Load(
          R"({"template":{"root":{"id":"root","type":"Column","style":{"padding":12},"children":[{"id":"left","type":"View","children":[{"id":"child","type":"View","style":{"width":80}}]},{"id":"right","type":"View"}]}},"data":{}})") ==
      "{}");
  auto* child = reloaded.FindElement("child");
  auto* root = reloaded.FindElement("root");
  assert(
      reloaded.Load(
          R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"left","type":"View"},{"id":"right","type":"View","children":[{"id":"child","type":"View"}]}]}},"data":{}})") ==
      "{}");
  assert(reloaded.FindElement("child") == child && reloaded.FindElement("root") == root);
  assert(child->parent == reloaded.FindElement("right"));
  assert(!child->layout.width && root->layout.padding == 0);
  assert(reloaded.NodeStatistics().created == 4 && reloaded.NodeStatistics().removed == 0);

#ifndef TEMPLATEX_NO_YOGA
  TemplateAssembler::RenderTask delayed;
  {
    TemplateAssembler pending;
    assert(
        pending.Load(
            R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"${data.value}"},"style":{"height":20}}},"data":{"value":"old"}})") ==
        "{}");
    delayed = pending.PrepareRender(200);
    auto* identity = pending.FindElement("text");
    assert(pending.UpdateData(R"({"value":"new"})") == "{}");
    assert(pending.FindElement("text") == identity);
  }
  TemplateAssembler::RenderCache delayed_cache;
  auto old_render = delayed(nullptr, nullptr, delayed_cache);
  assert(old_render.find("\"text\":\"old\"") != std::string::npos);
#endif
}
