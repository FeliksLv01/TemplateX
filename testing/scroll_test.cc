#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include <rapidjson/document.h>

#include "core/renderer/template_assembler.h"

namespace {
void Measure(void*, const char*, float width, int, float, int, float* measured_width,
             float* measured_height) {
  *measured_width = width;
  *measured_height = 20;
}
}  // namespace

int main() {
  const auto path =
      std::filesystem::path(__FILE__).parent_path().parent_path() / "examples/shared/scroll.json";
  std::ifstream file(path);
  const std::string source(std::istreambuf_iterator<char>{file}, {});
  templatex::TemplateAssembler instance;
  assert(instance.Load(source) == "{}");
  auto* vertical = instance.FindElement("vertical");
  auto* horizontal = instance.FindElement("horizontal");
  assert(vertical && horizontal);
  assert(horizontal->layout.flex_direction == templatex::FlexDirection::kRow);
  templatex_rapidjson::Document result;
  const auto render = instance.Render(390, Measure);
  result.Parse(render.c_str());
  assert(!result.HasParseError() && !result.HasMember("error"));
  double viewport = 0;
  double content = 0;
  double horizontal_content = 0;
  for (const auto& node : result["nodes"].GetArray()) {
    const std::string id = node["id"].GetString();
    if (id == "vertical") {
      viewport = node["height"].GetDouble();
    }
    if (id == "body") {
      content = node["height"].GetDouble();
    }
    if (id == "strip") {
      horizontal_content = node["width"].GetDouble();
    }
  }
  assert(viewport == 260 && content >= 30 * 72);
  assert(horizontal_content >= 10 * 150);
  const auto before = instance.RenderTree();
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"root","type":"Scroll","props":{"orientation":"diagonal"},"children":[]}},"data":{}})")
          .find("orientation") != std::string::npos);
  assert(instance.RenderTree() == before);
  assert(instance
             .Load(R"({"template":{"root":{"id":"root","type":"Scroll","children":[]}},"data":{}})")
             .find("exactly one") != std::string::npos);
  assert(instance.RenderTree() == before);
  templatex::TemplateAssembler dynamic;
  assert(
      dynamic.Load(
          R"({"template":{"root":{"id":"root","type":"Scroll","props":{"orientation":"${data.axis}"},"style":{"width":300,"height":120},"children":[{"id":"body","type":"View","style":{"width":500,"height":700}}]}},"data":{"axis":"vertical"}})") ==
      "{}");
  const auto* body = dynamic.FindElement("body");
  assert(dynamic.UpdateData(R"({"axis":"horizontal"})") == "{}");
  assert(dynamic.FindElement("root")->layout.flex_direction == templatex::FlexDirection::kRow);
  assert(dynamic.FindElement("body") == body);
  const auto updated = dynamic.RenderTree();
  assert(dynamic.UpdateData(R"({"axis":"diagonal"})").find("orientation") != std::string::npos);
  assert(dynamic.RenderTree() == updated);
}
