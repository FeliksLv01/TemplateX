#include <cassert>
#include <string>

#include "core/renderer/template_assembler.h"
using namespace templatex;

int main() {
  TemplateAssembler d;
  const std::string source =
      R"({"template":{"root":{"id":"input","type":"TextField","props":{"value":"${data.value}","disabled":"${data.disabled}","readOnly":"${data.readOnly}"},"style":{"height":44},"events":{"input":{"action":"set","params":{"value":"${event.payload.value}","count":"${data.count + 1}"}}}}},"data":{"value":"start","disabled":false,"readOnly":false,"count":0}})";
  assert(d.Load(source) == "{}");
  auto* node = d.FindElement("input");
  const auto handle = node->input_action;
  assert(node && node->value == "start" && !handle.empty());
  TemplateAssembler::RenderCache cache;
  auto render = [&] { return d.PrepareRender(200)(nullptr, nullptr, cache); };
  render();
  const auto layouts = cache.layout_requests;
  assert(d.Dispatch(handle, R"({"value":"中文输入","isComposing":false})") == "{}");
  render();
  assert(d.FindElement("input") == node && node->value == "中文输入");
  assert(cache.layout_requests == layouts);
  assert(d.UpdateData(R"({"value":"external"})") == "{}");
  assert(node->value == "external" && node->input_action == handle);
  assert(d.UpdateData(R"({"value":3})") != "{}");
  assert(d.UpdateData(R"({"value":"two\nlines"})") != "{}");
  assert(node->value == "external");
  assert(d.Dispatch(handle, R"({"value":12})") != "{}");
  assert(d.UpdateData(R"({"readOnly":true})") == "{}");
  assert(d.Dispatch(handle, R"({"value":"blocked"})") != "{}");
  assert(d.UpdateData(R"({"readOnly":false,"disabled":true})") == "{}");
  assert(d.Dispatch(handle, R"({"value":"blocked"})") != "{}");
  assert(d.UpdateData(R"({"disabled":false})") == "{}");
  assert(d.Dispatch(handle, R"({"value":""})") == "{}");
  assert(node->value.empty());
  assert(
      d.Load(
          R"({"template":{"root":{"id":"input","type":"TextField","style":{"height":44}}},"data":{}})") ==
      "{}");
  assert(d.Dispatch(handle, R"({"value":"stale"})") != "{}");
  assert(d.FindElement("input")->value.empty());
  ElementData data;
  data.type = ComponentType::kTextField;
  assert(data.ApplyProperty(PropertyDomain::kProps, "value", Value(std::string("test"))).ok());
  assert(data.ApplyProperty(PropertyDomain::kProps, "value", std::nullopt).ok());
  assert(data.value.empty());
  assert(data.ApplyProperty(PropertyDomain::kProps, "readOnly", Value(true)).ok());
  assert(data.ApplyProperty(PropertyDomain::kProps, "readOnly", std::nullopt).ok());
  assert(!data.read_only);
}
