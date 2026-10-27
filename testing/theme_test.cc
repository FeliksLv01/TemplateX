#include <rapidjson/document.h>

#include <cassert>
#include <string>

#include "core/renderer/template_assembler.h"

using namespace templatex;
namespace json = templatex_rapidjson;

int main() {
  const std::string light =
      R"({"color":{"title":"#112233","unused":"#000000"},"font":{"body":{"fontSize":14,"fontWeight":400,"lineHeight":22}}})";
  const std::string dark =
      R"({"color":{"title":"#EEEEEE","unused":"#000000"},"font":{"body":{"fontSize":14,"fontWeight":400,"lineHeight":22}}})";
  const std::string large =
      R"({"color":{"title":"#EEEEEE","unused":"#000000"},"font":{"body":{"fontSize":20,"fontWeight":400,"lineHeight":30}}})";
  TemplateAssembler instance;
  assert(instance.UpdateTheme(light) == "{}");
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"title","type":"Text","props":{"text":"${data.text}"},"style":{"color":"${theme.color.title}","fontSize":"${theme.font.body.fontSize}","lineHeight":"${theme.font.body.lineHeight}"}},{"id":"plain","type":"Text","props":{"text":"unchanged"}}]}},"data":{"text":"retained"}})") ==
      "{}");
  const auto* identity = instance.FindElement("title");
  TemplateAssembler::RenderCache layout;
  int calls = 0;
  auto measure = [](void* context, const char* input, float, int, float, int, float* w, float* h) {
    ++*static_cast<int*>(context);
    json::Document spec;
    spec.Parse(input);
    *w = 80;
    *h = static_cast<float>(spec["fontSize"].GetDouble()) * 2;
  };
  auto render = [&] { return instance.PrepareRender(300)(measure, &calls, layout); };
  assert(render().find("error") == std::string::npos);
  const int mounted = calls;
  auto evaluated = instance.BindingEvaluations();
  assert(instance.UpdateTheme(dark) == "{}");
  assert(instance.BindingEvaluations() == evaluated + 1);  // Only the color binding.
  assert(render().find("error") == std::string::npos && calls == mounted);
  assert(instance.FindElement("title") == identity);
  assert(instance.RenderTree().find("retained") != std::string::npos);
  evaluated = instance.BindingEvaluations();
  assert(instance.UpdateTheme(dark) == "{}" && instance.BindingEvaluations() == evaluated);
  assert(instance.UpdateTheme(large) == "{}");
  assert(render().find("error") == std::string::npos && calls > mounted);
  const auto stable = instance.RenderTree();
  assert(instance.UpdateTheme(R"({"color":{},"font":{}})") != "{}");
  assert(instance.RenderTree() == stable);
  assert(instance.UpdateData(R"({"text":"updated"})") == "{}");
  assert(instance.RenderTree().find("updated") != std::string::npos);
  assert(instance.UpdateTheme(R"({"color":{"bad":"red"},"font":{}})") != "{}");
  assert(instance.UpdateTheme(R"({"color":{},"font":{"body":{"fontSize":20,"fontWeight":450}}})") !=
         "{}");
  // A component has an isolated props scope but shares the read-only theme.
  TemplateAssembler composed;
  assert(composed.UpdateTheme(light) == "{}");
  assert(
      composed.Load(
          R"({"template":{"components":{"Label":{"props":{"text":"string"},"root":{"id":"label","type":"Text","props":{"text":"${props.text}"},"style":{"color":"${theme.color.title}"}}}},"root":{"id":"component","type":"Component","component":"Label","props":{"text":"value"}}},"data":{}})") ==
      "{}");
  assert(composed.UpdateTheme(dark) == "{}");
  assert(composed.RenderTree().find("#EEEEEE") != std::string::npos);
  TemplateAssembler list;
  assert(list.UpdateTheme(light) == "{}");
  assert(
      list.Load(
          R"({"template":{"components":{"Cell":{"props":{},"root":{"id":"cell","type":"Text","props":{"text":"row"},"style":{"color":"${theme.color.title}","fontSize":"${theme.font.body.fontSize}"}}}},"root":{"id":"list","type":"List","props":{"items":"${data.rows}"},"style":{"height":100},"cells":{"row":{"component":"Cell","props":{}}}}},"data":{"rows":[{"key":"a","type":"row"},{"key":"b","type":"row"}]}})") ==
      "{}");
  assert(list.SetListWindow("list", 0, 1) == "{}");
  const auto* cell = list.FindElement("list/a/row/cell/cell");
  assert(cell);
  assert(list.UpdateTheme(large) == "{}");
  assert(list.FindElement("list/a/row/cell/cell") == cell);
  assert(list.SetListWindow("list", 1, 1) == "{}");
  assert(list.FindElement("list/b/row/cell/cell"));
  const auto tree = list.RenderTree();
  assert(tree.find("#EEEEEE") != std::string::npos);
  assert(tree.find("\"fontSize\":20") != std::string::npos);
  // Pure references in text/layout and conditional colors keep general expression semantics.
  TemplateAssembler mixed;
  assert(mixed.UpdateTheme(light) == "{}");
  assert(
      mixed.Load(
          R"({"template":{"root":{"id":"mixed","type":"Text","props":{"text":"${theme.color.title}"},"style":{"width":"${theme.font.body.fontSize}","color":"${data.selected ? theme.color.title : theme.color.unused}","borderColor":"${ theme['color']['title'] }","fontWeight":"${theme.font.body.fontWeight}"}}},"data":{"selected":true}})") ==
      "{}");
  assert(mixed.UpdateTheme(large) == "{}");
  assert(mixed.RenderTree().find("#EEEEEE") != std::string::npos);
  assert(mixed.UpdateData(R"({"selected":false})") == "{}");
  assert(mixed.RenderTree().find("#000000") != std::string::npos);
  const auto mixed_stable = mixed.RenderTree();
  assert(
      mixed.UpdateTheme(
          R"({"color":{"unused":"#000000"},"font":{"body":{"fontSize":20,"fontWeight":400}}})") !=
      "{}");
  assert(mixed.RenderTree() == mixed_stable);
  // Wrapper styles retain structural dependency handling and rollback.
  TemplateAssembler wrapper;
  assert(wrapper.UpdateTheme(light) == "{}");
  assert(
      wrapper.Load(
          R"({"template":{"components":{"Label":{"props":{},"root":{"id":"label","type":"Text","props":{"text":"wrapped"}}}},"root":{"id":"component","type":"Component","component":"Label","props":{},"style":{"color":"${theme.color.title}"}}},"data":{}})") ==
      "{}");
  assert(wrapper.UpdateTheme(dark) == "{}");
  assert(wrapper.RenderTree().find("#EEEEEE") != std::string::npos);
}
