#include <cassert>
#include <cmath>
#include <string>

#include "core/layout/yoga/yoga_layout_engine.h"
#include "core/renderer/template_assembler.h"

using namespace templatex;

int main() {
  ComponentNode root;
  root.id = "root";
  root.layout.width = 200;
  root.layout.gap = 7;
  ComponentNode branch;
  branch.id = "branch";
  branch.layout.height = 40;
  ComponentNode leaf;
  leaf.id = "leaf";
  int measurements = 0;
  leaf.measure = [&](float, MeasureMode, float, MeasureMode) {
    ++measurements;
    return MeasuredSize{50, 20};
  };
  branch.children = {leaf};
  ComponentNode following;
  following.id = "following";
  following.layout.height = 10;
  root.children = {branch, following};
  YogaLayoutEngine yoga;
  LayoutResult result;
  auto frame = [&](const char* id) {
    for (const auto& item : result.frames) {
      if (item.component_id == id) {
        return item.frame;
      }
    }
    assert(false);
    return result.frames.front().frame;
  };
  root.children[0].layout.display_none = true;
  assert(yoga.Layout(root, {200, NAN}, &result).ok());
  assert(measurements == 0);
  assert(frame("branch").width == 0 && frame("branch").height == 0);
  assert(frame("leaf").width == 0 && frame("leaf").height == 0);
  assert(frame("following").y == 0);  // No gap for a hidden child.
  root.children[0].layout.display_none = false;
  assert(yoga.Layout(root, {200, NAN}, &result).ok());
  assert(measurements > 0 && frame("following").y == 47);
  const auto created = yoga.statistics().created;
  root.children[0].layout.display_none = true;
  assert(yoga.Layout(root, {200, NAN}, &result).ok());
  assert(yoga.statistics().created == created);
  assert(frame("leaf").height == 0 && frame("following").y == 0);

  TemplateAssembler instance;
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"branch","type":"View","style":{"display":"${data.display}"},"children":[{"id":"button","type":"Button","props":{"text":"${data.title}"},"events":{"press":{"action":"set","params":{"clicked":true}}}}]}]}},"data":{"display":"flex","title":"before"}})") ==
      "{}");
  const auto* branch_node = instance.FindElement("branch");
  const auto* button = instance.FindElement("button");
  const auto handle = button->action;
  assert(instance.UpdateData(R"({"display":"none","title":"while hidden"})") == "{}");
  assert(instance.FindElement("branch") == branch_node && instance.FindElement("button") == button);
  assert(button->text == "while hidden");  // Hidden subscriptions stay active.
  assert(instance.Dispatch(handle) != "{}");
  const auto stable = instance.RenderTree();
  assert(instance.UpdateData(R"({"display":"block","title":"invalid"})") != "{}");
  assert(instance.RenderTree() == stable);
  assert(instance.UpdateData(R"({"display":"flex"})") == "{}");
  assert(instance.Dispatch(handle) == "{}");
  assert(instance.FindElement("button") == button && button->text == "while hidden");
  ElementData data;
  assert(data.ApplyProperty(PropertyDomain::kStyle, "display", Value(std::string("none"))).ok());
  assert(data.layout.display_none);
  assert(data.ApplyProperty(PropertyDomain::kStyle, "display", std::nullopt).ok());
  assert(!data.layout.display_none);
}
