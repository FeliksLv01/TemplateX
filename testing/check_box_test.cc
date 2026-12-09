#include <cassert>
#include <string>

#include "core/renderer/template_assembler.h"
using namespace templatex;

int main() {
  TemplateAssembler d;
  const std::string source =
      R"({"template":{"root":{"id":"check","type":"CheckBox","props":{"checked":"${data.checked}","indeterminate":"${data.half}","disabled":"${data.disabled}","shape":"${data.shape}"},"style":{"checkedColor":"${data.tint}"},"events":{"change":{"action":"set","params":{"checked":"${event.payload.checked}","half":"${event.payload.indeterminate}"}}}}},"data":{"checked":false,"half":true,"disabled":false,"shape":"circle","tint":"#3077F1"}})";
  assert(d.Load(source) == "{}");
  const auto* node = d.FindElement("check");
  assert(node && !node->checked && node->indeterminate);
  const auto handle = node->change_action;
  assert(!handle.empty() && node->layout.width == 20 && node->layout.height == 20);
  TemplateAssembler::RenderCache cache;
  auto render = [&] { return d.PrepareRender(200)(nullptr, nullptr, cache); };
  render();
  const auto layouts = cache.layout_requests;
  assert(d.Dispatch(handle, R"({"checked":true,"indeterminate":false})") == "{}");
  render();
  assert(d.FindElement("check") == node && node->checked && !node->indeterminate);
  assert(cache.layout_requests == layouts);
  assert(d.UpdateData(R"({"checked":false,"shape":"square","tint":"#FF000080"})") == "{}");
  render();
  assert(!node->checked && node->shape == CheckBoxShape::kSquare &&
         node->checked_color == "#FF000080");
  assert(cache.layout_requests == layouts);
  assert(d.UpdateData(R"({"checked":"true"})") != "{}");
  assert(d.UpdateData(R"({"shape":"triangle","checked":true})") != "{}");
  assert(d.UpdateData(R"({"tint":"red"})") != "{}");
  assert(!node->checked && node->shape == CheckBoxShape::kSquare &&
         node->checked_color == "#FF000080");
  assert(d.Dispatch(handle, R"({"checked":"true","indeterminate":false})") != "{}");
  assert(d.Dispatch(handle, R"({"checked":true,"indeterminate":"false"})") != "{}");
  assert(d.UpdateData(R"({"disabled":true})") == "{}");
  assert(d.Dispatch(handle, R"({"checked":true,"indeterminate":false})") != "{}");
  assert(!node->checked);
  ElementData value;
  value.type = ComponentType::kCheckBox;
  assert(value.ApplyProperty(PropertyDomain::kProps, "checked", Value(true)).ok());
  assert(value.ApplyProperty(PropertyDomain::kProps, "checked", std::nullopt).ok() &&
         !value.checked);
  assert(value.ApplyProperty(PropertyDomain::kProps, "shape", Value(std::string("square"))).ok());
  assert(value.ApplyProperty(PropertyDomain::kProps, "shape", std::nullopt).ok() &&
         value.shape == CheckBoxShape::kCircle);
  assert(value.ApplyProperty(PropertyDomain::kStyle, "width", std::nullopt).ok() &&
         value.layout.width == 20);
  assert(d.Load(R"({"template":{"root":{"id":"check","type":"CheckBox"}},"data":{}})") == "{}");
  assert(d.Dispatch(handle, R"({"checked":true,"indeterminate":false})") != "{}");
  assert(
      d.Load(
          R"({"template":{"root":{"id":"check","type":"CheckBox","events":{"press":{"action":"set","params":{}}}}},"data":{}})") !=
      "{}");
}
