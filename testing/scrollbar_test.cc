#include <cassert>
#include <string>

#include "core/renderer/template_assembler.h"

using namespace templatex;

int main() {
  TemplateAssembler instance;
  const std::string source =
      R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"scroll","type":"Scroll","props":{"scrollBarEnable":"${data.bars}"},"style":{"height":60},"children":[{"id":"content","type":"View","style":{"height":200}}]},{"id":"list","type":"List","props":{"items":[{"id":"a"}],"scrollBarEnable":"${data.bars}"},"template":{"id":"cell","type":"View","style":{"height":40}}}]}},"data":{"bars":false}})";
  assert(instance.Load(source) == "{}");
  TemplateAssembler::RenderCache cache;
  auto render = [&] { return instance.PrepareRender(200)(nullptr, nullptr, cache); };
  render();
  const auto layouts = cache.layout_requests;
  const auto* scroll = instance.FindElement("scroll");
  const auto* list = instance.FindElement("list");
  assert(scroll && list && !scroll->scroll_bar_enable && !list->scroll_bar_enable);
  assert(instance.UpdateData(R"({"bars":true})") == "{}");
  render();
  assert(scroll == instance.FindElement("scroll") && scroll->scroll_bar_enable);
  assert(list == instance.FindElement("list") && list->scroll_bar_enable);
  assert(cache.layout_requests == layouts);
  assert(instance.UpdateData(R"({"bars":"false"})") != "{}");
  assert(scroll->scroll_bar_enable && list->scroll_bar_enable);
  assert(instance.UpdateData(R"({"bars":true})") == "{}");
  render();
  assert(cache.layout_requests == layouts);
  ElementData value;
  value.type = ComponentType::kScroll;
  assert(value.scroll_bar_enable);
  assert(value.ApplyProperty(PropertyDomain::kProps, "scrollBarEnable", Value(false)).ok());
  assert(!value.scroll_bar_enable);
  assert(value.ApplyProperty(PropertyDomain::kProps, "scrollBarEnable", std::nullopt).ok());
  assert(value.scroll_bar_enable);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"bad","type":"View","props":{"scrollBarEnable":false}}},"data":{}})") !=
      "{}");
}
