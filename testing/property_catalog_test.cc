#include "core/component/property_catalog.h"
#include "core/document/document.h"

#include <cassert>
#include <array>
#include <iostream>

using namespace templatex;

int main() {
  assert(Value(1.0) != Value(true));
  assert(Value() != Value(Value::Object{}));
  assert(Value(Value::Object{{"a", Value(1.0)}, {"b", Value(true)}}) ==
         Value(Value::Object{{"b", Value(true)}, {"a", Value(1.0)}}));
  TemplateDocument unchanged;
  assert(unchanged.Load(R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"same"},"style":{"fontSize":"${data.a ? 16 : data.b}","width":"${data.size.width}"}}},"data":{"a":true,"b":16,"size":{"width":200,"height":20}}})") == "{}");
  TemplateDocument::RenderCache layout_cache;
  int measurements = 0;
  auto render = [&] {
    return unchanged.PrepareRender(390)(
      [](void* context, const char*, float, int, float, int, float* w, float* h) {
        ++*static_cast<int*>(context); *w = 50; *h = 20;
      }, &measurements, layout_cache);
  };
  render();
  const int initial_measurements = measurements;
  const auto initial_preparations = layout_cache.prepared_layout_nodes;
  const auto initial_layout_requests = layout_cache.layout_requests;
  assert(initial_measurements > 0);
  assert(unchanged.UpdateData(R"({"a":false,"size":{"height":20,"width":200.0}})") == "{}");
  render();
  assert(measurements == initial_measurements);
  assert(layout_cache.prepared_layout_nodes == initial_preparations);
  assert(layout_cache.layout_requests == initial_layout_requests);
  // Equal output still updates reads: b is now the active branch.
  assert(unchanged.UpdateData(R"({"b":18})") == "{}");
  render();
  assert(measurements > initial_measurements);
  assert(layout_cache.layout_requests == initial_layout_requests + 1);
  auto view = FindComponent("View");
  auto label = FindComponent("Text");
  auto list = FindComponent("List");
  assert(view && label && list && !FindComponent("Unknown"));
  assert(view->support == ComponentSupport::kImplemented);
  constexpr std::array placeholders = {
      "AudioPlayer", "CheckBox", "ChoicePicker", "DateTimeInput",
      "Divider", "Icon", "Modal", "Slider", "Tabs", "TextField", "Video",
  };
  for (auto name : placeholders) {
    auto* component = FindComponent(name);
    assert(component && component->support == ComponentSupport::kPlaceholder);
    assert(ComponentName(component->type) == name);
    assert(!FindProperty(component->type, PropertyDomain::kStyle, "width"));
  }
  assert(!FindProperty(view->type, PropertyDomain::kProps, "text"));
  assert(!FindProperty(view->type, PropertyDomain::kStyle, "fontSize"));
  auto image = FindComponent("Image");
  assert(image && image->support == ComponentSupport::kImplemented);
  auto card = FindComponent("Card");
  assert(card && card->support == ComponentSupport::kImplemented && card->can_have_children);
  assert(FindProperty(image->type, PropertyDomain::kProps, "url"));
  assert(FindProperty(image->type, PropertyDomain::kStyle, "aspectRatio"));
  assert(FindProperty(label->type, PropertyDomain::kProps, "text"));
  assert(FindProperty(list->type, PropertyDomain::kProps, "items"));
  auto width = FindProperty(view->type, PropertyDomain::kStyle, "minWidth");
  assert(width && width->id == PropertyId::kMinWidth && width->scope == UpdateScope::kLayout);
  std::string error;
  assert(ValidateProperty(*width, Value(180.0), &error));
  assert(!ValidateProperty(*width, Value(-1.0), &error));
  LayoutStyle layout;
  ApplyLayoutProperty(width->id, 180, &layout);
  assert(layout.min_width == 180);

  TemplateDocument document;
  auto placeholder_error = document.Load(R"({"template":{"root":{"id":"root","type":"Icon"}},"data":{}})");
  assert(placeholder_error.find("component not implemented: Icon") != std::string::npos);
  assert(document.Render(390).find("no template loaded") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"image","type":"Image","props":{"url":"${data.url}","description":"cover image","fit":"cover"},"style":{"width":200,"aspectRatio":"${data.ratio}"}}},"data":{"url":"asset://cover","ratio":2}})") == "{}");
  auto image_render = document.Render(200);
  assert(image_render.find("\"url\":\"asset://cover\"") != std::string::npos);
  assert(image_render.find("\"height\":100") != std::string::npos);
  assert(document.UpdateData(R"({"url":"asset://next"})") == "{}");
  assert(document.Render(200).find("\"url\":\"asset://next\"") != std::string::npos);
  assert(document.UpdateData(R"({"ratio":4})") == "{}");
  assert(document.Render(200).find("\"height\":50") != std::string::npos);
  assert(document.UpdateData(R"({"ratio":0})").find("must be positive") != std::string::npos);
  assert(document.Render(200).find("\"height\":50") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"image","type":"Image","props":{"url":"x","fit":"stretch"}}},"data":{}})").find("must be fill, contain") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"image","type":"Image","style":{"width":200,"aspectRatio":2}}},"data":{}})").find("props.url is required") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":200,"aspectRatio":2}}]}},"data":{}})") == "{}");
  auto nested_image = document.Render(390);
  assert(nested_image.find("\"height\":100") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"surface","type":"Card","children":[{"id":"body","type":"View","style":{"height":20}}]}},"data":{}})") == "{}");
  auto card_render = document.Render(200);
  assert(card_render.find("\"type\":\"Card\"") != std::string::npos);
  assert(card_render.find("\"padding\":16") != std::string::npos);
  assert(card_render.find("\"height\":52") != std::string::npos);
  assert(card_render.find("\"x\":16") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"surface","type":"Card"}},"data":{}})").find("requires exactly one child") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"surface","type":"Card","children":[{"id":"one","type":"View"},{"id":"two","type":"View"}]}},"data":{}})").find("requires exactly one child") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"root","type":"View","props":{"text":"bad"}}},"data":{}})").find("unsupported") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"root","type":"View","style":{"fontSize":16}}},"data":{}})").find("unsupported") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"root","type":"View","style":{"minWidth":180,"maxWidth":200,"flexShrink":1}}},"data":{}})") == "{}");
  auto rendered = document.Render(160);
  assert(rendered.find("\"width\":180") != std::string::npos);
  assert(document.Load(R"({"template":{"root":{"id":"root","type":"View","style":{"gap":"${data.spacing}"}}},"data":{"spacing":4}})") == "{}");
  auto before_invalid_patch = document.Render(390);
  assert(document.UpdateData(R"({"spacing":"wrong"})").find("must be number") != std::string::npos);
  assert(document.Render(390) == before_invalid_patch);
  TemplateDocument custom;
  assert(custom.RegisterComponent(R"({"name":"BusinessBadge","props":{"label":"string","count":"number","active":"boolean"}})") == "{}");
  assert(custom.RegisterComponent(R"({"name":"Button","props":{}})").find("already registered") != std::string::npos);
  assert(custom.Load(R"({"template":{"root":{"id":"badge","type":"BusinessBadge","props":{"label":"${data.label}","count":"${data.count}","active":true},"style":{"height":24}}},"data":{"label":"Draft","count":2}})") == "{}");
  auto custom_render = custom.Render(390);
  assert(custom_render.find("\"type\":\"BusinessBadge\"") != std::string::npos);
  assert(custom_render.find("\"props\":{\"active\":true,\"count\":2.0,\"label\":\"Draft\"}") != std::string::npos);
  assert(custom.UpdateData(R"({"label":"Published"})") == "{}");
  assert(custom.Render(390).find("\"label\":\"Published\"") != std::string::npos);
  auto stable = custom.Render(390);
  assert(custom.UpdateData(R"({"count":"invalid"})").find("must be number") != std::string::npos);
  assert(custom.Render(390) == stable);
  assert(custom.RegisterComponent(R"({"name":"Late","props":{}})").find("before load") != std::string::npos);
  TemplateDocument composed;
  const char* reusable = R"({"template":{"components":{"HeadingBlock":{"props":{"label":"string","next":"string"},"root":{"id":"root","type":"Column","children":[{"id":"title","type":"Text","props":{"text":"${props.label}"},"style":{"height":20}},{"id":"button","type":"Button","props":{"text":"Change"},"events":{"press":{"action":"set","params":{"a":"${props.next}"}}}}]}}},"root":{"id":"page","type":"Column","children":[{"id":"first","type":"Component","component":"HeadingBlock","props":{"label":"${data.a}","next":"Updated"},"style":{"padding":4}},{"id":"second","type":"Component","component":"HeadingBlock","props":{"label":"${data.b}","next":"Other"}}]}},"data":{"a":"First","b":"Second"}})";
  assert(composed.Load(reusable) == "{}");
  auto composed_json = composed.Render(390);
  assert(composed_json.find("\"id\":\"first/title\"") != std::string::npos);
  assert(composed_json.find("\"id\":\"second/title\"") != std::string::npos);
  assert(composed_json.find("\"padding\":4") != std::string::npos);
  assert(composed_json.find("\"text\":\"First\"") != std::string::npos);
  assert(composed_json.find("\"text\":\"Second\"") != std::string::npos);
  auto first_button = composed_json.find("\"id\":\"first/button\"");
  assert(first_button != std::string::npos);
  auto action_start = composed_json.find("\"action\":\"", first_button) + std::string("\"action\":\"").size();
  auto action_end = composed_json.find('"', action_start);
  auto first_action = composed_json.substr(action_start, action_end - action_start);
  assert(!first_action.empty());
  assert(composed.Dispatch(first_action) == "{}");
  assert(composed.Render(390).find("\"text\":\"Updated\"") != std::string::npos);
  assert(composed.UpdateData(R"({"b":"Changed"})") == "{}");
  assert(composed.Render(390).find("\"text\":\"Changed\"") != std::string::npos);
  auto stable_composition = composed.Render(390);
  assert(composed.UpdateData(R"({"a":12})").find("must be string") != std::string::npos);
  assert(composed.Render(390) == stable_composition);
  TemplateDocument recursive;
  assert(recursive.Load(R"({"template":{"components":{"Loop":{"root":{"id":"inner","type":"Component","component":"Loop"}}},"root":{"id":"outer","type":"Component","component":"Loop"}},"data":{}})").find("recursive composite") != std::string::npos);
  TemplateDocument nested;
  assert(nested.Load(R"({"template":{"components":{"Inner":{"props":{"label":"string"},"root":{"id":"root","type":"Text","props":{"text":"${props.label}"},"style":{"height":20}}},"Outer":{"props":{"label":"string"},"root":{"id":"root","type":"Column","children":[{"id":"inner","type":"Component","component":"Inner","props":{"label":"${props.label}"}}]}}},"root":{"id":"outer","type":"Component","component":"Outer","props":{"label":"${data.label}"}}},"data":{"label":"Nested"}})") == "{}");
  assert(nested.Render(390).find("\"text\":\"Nested\"") != std::string::npos);
  assert(nested.UpdateData(R"({"label":"Forwarded"})") == "{}");
  assert(nested.Render(390).find("\"text\":\"Forwarded\"") != std::string::npos);
  std::cout << "PASS: typed component/property catalog, Yoga projection, dynamic validation rollback\n";
}
