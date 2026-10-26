#include <cassert>
#include <string>

#include "core/document/document.h"

using namespace templatex;

int main() {
  TemplateDocument document;
  const std::string source =
      R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"scroll","type":"Scroll","props":{"scrollBarEnable":"${data.bars}"},"style":{"height":60},"children":[{"id":"content","type":"View","style":{"height":200}}]},{"id":"list","type":"List","props":{"items":[{"id":"a"}],"scrollBarEnable":"${data.bars}"},"template":{"id":"cell","type":"View","style":{"height":40}}}]}},"data":{"bars":false}})";
  assert(document.Load(source) == "{}");
  TemplateDocument::RenderCache cache;
  auto render = [&] { return document.PrepareRender(200)(nullptr, nullptr, cache); };
  render();
  const auto layouts = cache.layout_requests;
  const auto* scroll = document.FindElement("scroll");
  const auto* list = document.FindElement("list");
  assert(scroll && list && !scroll->scroll_bar_enable && !list->scroll_bar_enable);
  assert(document.UpdateData(R"({"bars":true})") == "{}");
  render();
  assert(scroll == document.FindElement("scroll") && scroll->scroll_bar_enable);
  assert(list == document.FindElement("list") && list->scroll_bar_enable);
  assert(cache.layout_requests == layouts);
  assert(document.UpdateData(R"({"bars":"false"})") != "{}");
  assert(scroll->scroll_bar_enable && list->scroll_bar_enable);
  assert(document.UpdateData(R"({"bars":true})") == "{}");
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
      document.Load(
          R"({"template":{"root":{"id":"bad","type":"View","props":{"scrollBarEnable":false}}},"data":{}})") !=
      "{}");
}
