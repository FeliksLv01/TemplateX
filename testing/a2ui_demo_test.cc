#include "core/a2ui/demo_surface.h"
#include "core/document/document.h"

#include <cassert>
#include <string>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

int main() {
  templatex::A2UIDemoSurface surface;
  assert(surface.Apply(R"({"version":"v0.9.1","createSurface":{"surfaceId":"demo","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}})").find("\"ready\":false") != std::string::npos);
  assert(surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/","value":{"label":"Before","clicks":0}}})").find("\"ready\":false") != std::string::npos);
  auto tree = surface.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"demo","components":[{"id":"root","component":"Column","children":["label","button"]},{"id":"label","component":"Text","text":{"path":"/label"}},{"id":"button","component":"Button","child":"button_label","action":{"event":{"name":"tap","context":{"old":{"path":"/clicks"}}}}},{"id":"button_label","component":"Text","text":"Tap"}]}})");
  assert(tree.find("\"ready\":true") != std::string::npos);
  assert(tree.find("Before") != std::string::npos);
  assert(surface.Event("button").find("\"old\":0") != std::string::npos);
  assert(surface.Event("button").find("\"sourceComponentId\":\"button\"") != std::string::npos);
  auto updated = surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/label","value":"After"}})");
  assert(updated.find("After") != std::string::npos);
  assert(updated.find("Before") == std::string::npos);
  assert(surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/clicks","value":1}})").find("\"ready\":true") != std::string::npos);
  assert(surface.Event("button").find("\"old\":1") != std::string::npos);
  auto dynamic = surface.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"demo","components":[{"id":"root","component":"Column","children":["list","button"]},{"id":"list","component":"List","children":{"path":"/items","componentId":"item"}},{"id":"item","component":"Text","text":{"path":"title"}}]}})");
  assert(dynamic.find("\"ready\":true") != std::string::npos);
  dynamic = surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/items","value":[{"title":"First"},{"title":"Second"}]}})");
  assert(dynamic.find("__a2ui_list_0_item") != std::string::npos);
  assert(dynamic.find("First") != std::string::npos);
  assert(dynamic.find("Second") != std::string::npos);
  dynamic = surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/items/1/title","value":"Updated"}})");
  assert(dynamic.find("Updated") != std::string::npos);
  assert(surface.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"demo","components":[{"id":"item","component":"Unknown"}]}})").find("unsupported A2UI demo component") != std::string::npos);
  assert(surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/items/0/title","value":"Still text"}})").find("Still text") != std::string::npos);
  auto injected = surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/items/0/title","value":"${data.secret}"}})");
  templatex_rapidjson::Document decoded; decoded.Parse(injected.c_str());
  assert(!decoded.HasParseError() && decoded.HasMember("document"));
  templatex_rapidjson::StringBuffer buffer;
  templatex_rapidjson::Writer<templatex_rapidjson::StringBuffer> writer(buffer);
  decoded["document"].Accept(writer);
  templatex::TemplateDocument document;
  assert(document.Load({buffer.GetString(), buffer.GetSize()}) == "{}");
  const auto rendered = document.Render(300, [](void*, const char*, float, int, float, int, float* width, float* height) {
    *width = 100; *height = 20;
  });
  assert(rendered.find("${data.secret}") != std::string::npos);
  assert(surface.Apply(R"({"version":"v0.9.1","deleteSurface":{"surfaceId":"demo"}})") == "{\"deleted\":true}");
  assert(surface.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"demo","path":"/","value":{}}})").find("unknown surfaceId") != std::string::npos);
  templatex::A2UIDemoSurface progressive;
  assert(progressive.Apply(R"({"version":"v0.9.1","createSurface":{"surfaceId":"partial","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}})").find("\"ready\":false") != std::string::npos);
  const auto partial = progressive.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"partial","components":[{"id":"root","component":"Column","children":["title","later"]},{"id":"title","component":"Text","text":"Visible now"}]}})");
  assert(partial.find("\"ready\":true") != std::string::npos);
  assert(partial.find("\"pending\":true") != std::string::npos);
  assert(partial.find("Visible now") != std::string::npos);
  assert(partial.find("later") != std::string::npos);
  assert(progressive.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"partial","components":[{"id":"later","component":"Text","text":"Now here"}]}})").find("\"pending\":false") != std::string::npos);
  assert(progressive.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"partial","components":[{"id":"later","component":"Text","text":"No","bad":1}]}})").find("unsupported field") != std::string::npos);
  assert(progressive.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"partial","path":"/","value":{"fresh":"yes"}}})").find("Now here") != std::string::npos);
  templatex::A2UIDemoSurface scoped;
  assert(scoped.Apply(R"({"version":"v0.9.1","createSurface":{"surfaceId":"scoped","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}})").find("\"ready\":false") != std::string::npos);
  assert(scoped.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"scoped","path":"/","value":{"items":[{"name":"Alpha"},{"name":"Beta"}]}}})").find("\"ready\":false") != std::string::npos);
  const auto scoped_tree = scoped.Apply(R"({"version":"v0.9.1","updateComponents":{"surfaceId":"scoped","components":[{"id":"root","component":"List","children":{"path":"/items","componentId":"entry"}},{"id":"entry","component":"Column","children":["name","tap"]},{"id":"name","component":"Text","text":{"path":"name"}},{"id":"tap","component":"Button","child":"tap_label","action":{"event":{"name":"choose","context":{"selected":{"path":"name"}}}}},{"id":"tap_label","component":"Text","text":"Choose"}]}})");
  assert(scoped_tree.find("__a2ui_root_1_tap") != std::string::npos);
  assert(scoped.Event("__a2ui_root_1_tap").find("\"selected\":\"Beta\"") != std::string::npos);
  assert(scoped.Apply(R"({"version":"v0.9.1","updateDataModel":{"surfaceId":"scoped","path":"/items/1/name","value":"Gamma"}})").find("\"ready\":true") != std::string::npos);
  assert(scoped.Event("__a2ui_root_1_tap").find("\"selected\":\"Gamma\"") != std::string::npos);
}
