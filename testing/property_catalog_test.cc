#include "core/component/property_catalog.h"

#include <array>
#include <cassert>
#include <iostream>

#include "core/renderer/template_assembler.h"

using namespace templatex;

int main() {
  assert(Value(1.0) != Value(true));
  assert(Value() != Value(Value::Object{}));
  assert(Value(Value::Object{{"a", Value(1.0)}, {"b", Value(true)}}) ==
         Value(Value::Object{{"b", Value(true)}, {"a", Value(1.0)}}));
  TemplateAssembler unchanged;
  assert(
      unchanged.Load(
          R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"same"},"style":{"fontSize":"${data.a ? 16 : data.b}","width":"${data.size.width}"}}},"data":{"a":true,"b":16,"size":{"width":200,"height":20}}})") ==
      "{}");
  TemplateAssembler::RenderCache layout_cache;
  int measurements = 0;
  auto render = [&] {
    return unchanged.PrepareRender(390)(
        [](void* context, const char*, float, int, float, int, float* w, float* h) {
          ++*static_cast<int*>(context);
          *w = 50;
          *h = 20;
        },
        &measurements, layout_cache);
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
  assert(FindProperty(list->type, PropertyDomain::kProps, "items"));
  assert(!FindProperty(view->type, PropertyDomain::kProps, "items"));
  assert(CatalogSupportsNodeField("List", "template"));
  assert(CatalogSupportsNodeField("List", "cells"));
  assert(!CatalogSupportsNodeField("View", "cells"));
  assert(view->support == ComponentSupport::kImplemented);
  assert(FindEvent(view->type, "press") && FindEvent(label->type, "press"));
  assert(FindEvent(view->type, "press")->payload_type == EventPayloadType::kObject);
  assert(!FindEvent(view->type, "invented"));
  constexpr std::array kPlaceholders = {
      "AudioPlayer", "ChoicePicker", "DateTimeInput", "Icon", "Modal", "Video",
  };
  auto tabs = FindComponent("Tabs");
  assert(tabs && tabs->support == ComponentSupport::kImplemented && tabs->can_have_children);
  assert(FindEvent(tabs->type, "change") != nullptr);
  for (auto name : kPlaceholders) {
    auto* component = FindComponent(name);
    assert(component && component->support == ComponentSupport::kPlaceholder);
    assert(ComponentName(component->type) == name);
    assert(!FindProperty(component->type, PropertyDomain::kStyle, "width"));
    assert(!FindEvent(component->type, "press"));
  }
  assert(!FindProperty(view->type, PropertyDomain::kProps, "text"));
  assert(!FindProperty(view->type, PropertyDomain::kStyle, "fontSize"));
  auto image = FindComponent("Image");
  assert(image && image->support == ComponentSupport::kImplemented);
  auto card = FindComponent("Card");
  assert(card && card->support == ComponentSupport::kImplemented && card->can_have_children);
  assert(FindProperty(image->type, PropertyDomain::kProps, "url"));
  for (auto* component : {view, label, image, card, list, FindComponent("Button"),
                          FindComponent("Row"), FindComponent("Column")}) {
    auto* background = FindProperty(component->type, PropertyDomain::kStyle, "backgroundColor");
    assert(background && background->scope == UpdateScope::kPaint);
    auto* shadow = FindProperty(component->type, PropertyDomain::kStyle, "boxShadow");
    assert(shadow && shadow->scope == UpdateScope::kPaint);
    Value::Array layers{Value(Value::Array{Value(2.0), Value(-3.0), Value(8.0), Value(1.0),
                                           Value(0.0), Value(std::string("#12345678"))}),
                        Value(Value::Array{Value(0.0), Value(0.0), Value(4.0), Value(-2.0),
                                           Value(1.0), Value(std::string("#abcdef"))})};
    std::string shadow_error;
    assert(ValidateProperty(*shadow, Value(layers), &shadow_error));
    assert(ValidateProperty(*shadow, Value(Value::Array{}), &shadow_error));
    layers[0] = Value(Value::Array{Value(0.0), Value(0.0), Value(-1.0), Value(0.0), Value(0.0),
                                   Value(std::string("#123456"))});
    assert(!ValidateProperty(*shadow, Value(layers), &shadow_error));
    auto* ratio = FindProperty(component->type, PropertyDomain::kStyle, "aspectRatio");
    assert(ratio && ratio->scope == UpdateScope::kLayout);
    std::string ratio_error;
    assert(ValidateProperty(*ratio, Value(2.0), &ratio_error));
    assert(!ValidateProperty(*ratio, Value(0.0), &ratio_error));
    assert(!ValidateProperty(*ratio, Value(std::string("auto")), &ratio_error));
    auto* radius = FindProperty(component->type, PropertyDomain::kStyle, "borderRadius");
    auto* overflow = FindProperty(component->type, PropertyDomain::kStyle, "overflow");
    assert(radius && overflow && radius->scope == UpdateScope::kPaint &&
           overflow->scope == UpdateScope::kPaint);
    assert(ValidateProperty(*radius, Value(12.0), &ratio_error));
    assert(!ValidateProperty(*radius, Value(-1.0), &ratio_error));
    assert(ValidateProperty(*overflow, Value(std::string("hidden")), &ratio_error));
    assert(ValidateProperty(*overflow, Value(std::string("visible")), &ratio_error));
    assert(!ValidateProperty(*overflow, Value(std::string("scroll")), &ratio_error));
  }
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
  assert(!ValidateProperty(*width, Value(std::string("auto")), &error));
  for (auto* component : {view, label, image}) {
    for (auto name : {"width", "height"}) {
      auto* dimension = FindProperty(component->type, PropertyDomain::kStyle, name);
      assert(dimension && dimension->type == PropertyValueType::kDimension);
      assert(ValidateProperty(*dimension, Value(std::string("auto")), &error));
      assert(ValidateProperty(*dimension, Value(80.0), &error));
      assert(!ValidateProperty(*dimension, Value(std::string("wrap")), &error));
    }
  }
  auto* view_width = FindProperty(view->type, PropertyDomain::kStyle, "width");
  ApplyDimensionProperty(view_width->id, Value(80.0), &layout);
  assert(layout.width == 80);
  ApplyDimensionProperty(view_width->id, Value(std::string("auto")), &layout);
  assert(!layout.width);

  TemplateAssembler auto_document;
  assert(
      auto_document.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"width":200},"children":[{"id":"child","type":"View","style":{"width":"${data.width}","height":"${data.height}"},"children":[{"id":"label","type":"Text","props":{"text":"Hello"},"style":{"width":"auto","height":"auto"}}]}]}},"data":{"width":80,"height":80}})") ==
      "{}");
  assert(auto_document.RenderTree().find("\"width\":80") != std::string::npos);
  assert(auto_document.UpdateData(R"({"width":"auto","height":"auto"})") == "{}");
  auto auto_tree = auto_document.RenderTree();
  assert(auto_tree.find("\"width\":80") == std::string::npos);
  assert(auto_tree.find("\"height\":80") == std::string::npos);
  assert(auto_document.UpdateData(R"({"width":"wrap"})").find("or auto") != std::string::npos);
  assert(auto_document.RenderTree() == auto_tree);
  assert(auto_document.UpdateData(R"({"width":60,"height":40})") == "{}");
  assert(auto_document.RenderTree().find("\"width\":60") != std::string::npos);

  TemplateAssembler view_ratio;
  assert(
      view_ratio.Load(
          R"({"template":{"root":{"id":"view","type":"View","style":{"width":200,"aspectRatio":"${data.ratio}"},"children":[{"id":"label","type":"Text","props":{"text":"ratio"},"style":{"width":80,"aspectRatio":2}}]}},"data":{"ratio":2}})") ==
      "{}");
  assert(view_ratio.RenderTree().find("\"aspectRatio\":2") != std::string::npos);
  assert(view_ratio.UpdateData(R"({"ratio":4})") == "{}");
  assert(view_ratio.RenderTree().find("\"aspectRatio\":4") != std::string::npos);
  auto stable_ratio_tree = view_ratio.RenderTree();
  assert(view_ratio.UpdateData(R"({"ratio":0})").find("must be positive") != std::string::npos);
  assert(view_ratio.RenderTree() == stable_ratio_tree);
  TemplateAssembler rounded;
  assert(
      rounded.Load(
          R"({"template":{"root":{"id":"outer","type":"View","style":{"width":120,"height":80,"borderRadius":"${data.radius}","overflow":"${data.overflow}"},"children":[{"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":120,"height":80}}]}},"data":{"radius":16,"overflow":"hidden"}})") ==
      "{}");
  assert(rounded.RenderTree().find("\"borderRadius\":16") != std::string::npos);
  assert(rounded.RenderTree().find("\"overflow\":\"hidden\"") != std::string::npos);
  assert(rounded.UpdateData(R"({"radius":8,"overflow":"visible"})") == "{}");
  auto visible_tree = rounded.RenderTree();
  assert(visible_tree.find("\"borderRadius\":8") != std::string::npos);
  assert(visible_tree.find("\"overflow\":\"visible\"") != std::string::npos);
  assert(rounded.UpdateData(R"({"overflow":"scroll"})").find("must be hidden or visible") !=
         std::string::npos);
  assert(rounded.RenderTree() == visible_tree);

  TemplateAssembler bordered;
  assert(
      bordered.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"width":200,"borderWidth":[2,4,6,8],"borderColor":["#ff0000","#00ff0080","#0000ff","#ffffff"],"borderStyle":"solid","borderLeftStyle":"none","borderRadius":[[14,8],10,6,2],"borderTopRightRadius":"${data.corner}"},"children":[{"id":"child","type":"View","style":{"width":20,"height":20}}]}},"data":{"corner":[12,5]}})") ==
      "{}");
  auto border_tree = bordered.RenderTree();
  assert(border_tree.find("\"borderWidth\":[2.0,4.0,6.0,8.0]") != std::string::npos);
  assert(border_tree.find("\"borderTopRightRadius\":[12.0,5.0]") != std::string::npos);
  auto border_layout = bordered.Render(200);
  assert(border_layout.find("\"x\":0.0") != std::string::npos);
  assert(bordered.UpdateData(R"({"corner":[16,9]})") == "{}");
  assert(bordered.RenderTree().find("\"borderTopRightRadius\":[16.0,9.0]") != std::string::npos);
  auto border_stable = bordered.RenderTree();
  assert(bordered.UpdateData(R"({"corner":[-1,9]})").find("nonnegative") != std::string::npos);
  assert(bordered.RenderTree() == border_stable);
  assert(bordered.UpdateData(R"({"corner":["20.5%","30%"]})") == "{}");
  assert(bordered.RenderTree().find("\"borderTopRightRadius\":[\"20.5%\",\"30%\"]") !=
         std::string::npos);
  auto percent_stable = bordered.RenderTree();
  assert(bordered.UpdateData(R"({"corner":["-20%","30%"]})").find("nonnegative") !=
         std::string::npos);
  assert(bordered.RenderTree() == percent_stable);
  TemplateAssembler shorthand;
  assert(
      shorthand.Load(
          R"({"template":{"root":{"id":"box","type":"View","style":{"width":100,"height":80,"border":"${data.border}","borderLeft":"6 solid #ff0000"}}},"data":{"border":"2 dashed #112233"}})") ==
      "{}");
  auto shorthand_tree = shorthand.RenderTree();
  assert(shorthand_tree.find("\"borderWidth\":2") != std::string::npos);
  assert(shorthand_tree.find("\"borderLeftWidth\":6") != std::string::npos);
  assert(shorthand_tree.find("\"borderLeftColor\":\"#ff0000\"") != std::string::npos);
  assert(shorthand.UpdateData(R"({"border":"4 dotted #223344"})") == "{}");
  assert(shorthand.RenderTree().find("\"borderWidth\":4") != std::string::npos);
  auto shorthand_stable = shorthand.RenderTree();
  assert(shorthand.UpdateData(R"({"border":"red solid 2"})").find("width, style") !=
         std::string::npos);
  assert(shorthand.RenderTree() == shorthand_stable);
  assert(
      shorthand
          .Load(
              R"({"template":{"root":{"id":"box","type":"View","style":{"border":"red solid 2"}}},"data":{}})")
          .find("width, style") != std::string::npos);

  TemplateAssembler instance;
  auto placeholder_error =
      instance.Load(R"({"template":{"root":{"id":"root","type":"Icon"}},"data":{}})");
  assert(placeholder_error.find("component not implemented: Icon") != std::string::npos);
  assert(instance.Render(390).find("no template loaded") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"image","type":"Image","props":{"url":"${data.url}","description":"cover image","fit":"cover"},"style":{"width":200,"aspectRatio":"${data.ratio}"}}},"data":{"url":"asset://cover","ratio":2}})") ==
      "{}");
  auto image_render = instance.Render(200);
  assert(image_render.find("\"url\":\"asset://cover\"") != std::string::npos);
  assert(image_render.find("\"height\":100") != std::string::npos);
  assert(instance.UpdateData(R"({"url":"asset://next"})") == "{}");
  assert(instance.Render(200).find("\"url\":\"asset://next\"") != std::string::npos);
  assert(instance.UpdateData(R"({"ratio":4})") == "{}");
  assert(instance.Render(200).find("\"height\":50") != std::string::npos);
  assert(instance.UpdateData(R"({"ratio":0})").find("must be positive") != std::string::npos);
  assert(instance.Render(200).find("\"height\":50") != std::string::npos);
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"image","type":"Image","props":{"url":"x","fit":"stretch"}}},"data":{}})")
          .find("must be fill, contain") != std::string::npos);
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"image","type":"Image","style":{"width":200,"aspectRatio":2}}},"data":{}})")
          .find("props.url or src is required") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"image","type":"Image","props":{"src":"${data.src}","mode":"aspectFill","placeholder":"https://placehold.co/320x320/d97706/ffffff.png"},"style":{"width":200,"aspectRatio":2}}},"data":{"src":"https://placehold.co/480x320/2563eb/ffffff.png"}})") ==
      "{}");
  auto remote_image = instance.Render(200);
  assert(remote_image.find("\"fit\":\"cover\"") != std::string::npos);
  assert(remote_image.find("480x320/2563eb") != std::string::npos);
  assert(remote_image.find("320x320/d97706") != std::string::npos);
  assert(instance.UpdateData(R"({"src":"https://placehold.co/400x480/059669/ffffff.png"})") ==
         "{}");
  assert(instance.Render(200).find("400x480/059669") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"view","type":"View","style":{"backgroundColor":"#245d4c"},"children":[{"id":"text","type":"Text","props":{"text":"Hello"},"style":{"height":24,"backgroundColor":"#abcdef","color":"#173b36","fontSize":18,"fontWeight":600,"textAlign":"center","lineHeight":26,"letterSpacing":0.5}}]}},"data":{}})") ==
      "{}");
  auto styled_tree = instance.RenderTree();
  assert(styled_tree.find("\"backgroundColor\":\"#245d4c\"") != std::string::npos);
  assert(styled_tree.find("\"backgroundColor\":\"#abcdef\"") != std::string::npos);
  assert(styled_tree.find("\"color\":\"#173b36\"") != std::string::npos);
  assert(styled_tree.find("\"textAlign\":\"center\"") != std::string::npos);
  assert(styled_tree.find("\"lineHeight\":26") != std::string::npos);
  assert(styled_tree.find("\"letterSpacing\":0.5") != std::string::npos);
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"view","type":"View","style":{"backgroundColor":"red"}}},"data":{}})")
          .find("must be #RRGGBB") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"view","type":"View","style":{"backgroundColor":"${data.background}"},"children":[{"id":"text","type":"Text","props":{"text":"Hello"},"style":{"height":24,"color":"${data.foreground}"}}]}},"data":{"background":"#f4f8f6","foreground":"#173b36"}})") ==
      "{}");
  assert(instance.UpdateData(R"({"background":"#245d4c","foreground":"#ffffff"})") == "{}");
  auto updated_style = instance.RenderTree();
  assert(updated_style.find("\"backgroundColor\":\"#245d4c\"") != std::string::npos);
  assert(updated_style.find("\"color\":\"#ffffff\"") != std::string::npos);
  assert(instance.UpdateData(R"({"foreground":"bad"})").find("must be #RRGGBB") !=
         std::string::npos);
  assert(instance.RenderTree() == updated_style);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":200,"aspectRatio":2}}]}},"data":{}})") ==
      "{}");
  auto nested_image = instance.Render(390);
  assert(nested_image.find("\"height\":100") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"surface","type":"Card","children":[{"id":"body","type":"View","style":{"height":20}}]}},"data":{}})") ==
      "{}");
  auto card_render = instance.Render(200);
  assert(card_render.find("\"type\":\"Card\"") != std::string::npos);
  assert(card_render.find("\"padding\":16") != std::string::npos);
  assert(card_render.find("\"height\":52") != std::string::npos);
  assert(card_render.find("\"x\":16") != std::string::npos);
  assert(instance.Load(R"({"template":{"root":{"id":"surface","type":"Card"}},"data":{}})")
             .find("requires exactly one child") != std::string::npos);
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"surface","type":"Card","children":[{"id":"one","type":"View"},{"id":"two","type":"View"}]}},"data":{}})")
          .find("requires exactly one child") != std::string::npos);
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"root","type":"View","props":{"text":"bad"}}},"data":{}})")
          .find("unsupported") != std::string::npos);
  assert(
      instance
          .Load(
              R"({"template":{"root":{"id":"root","type":"View","style":{"fontSize":16}}},"data":{}})")
          .find("unsupported") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"minWidth":180,"maxWidth":200,"flexShrink":1}}},"data":{}})") ==
      "{}");
  auto rendered = instance.Render(160);
  assert(rendered.find("\"width\":180") != std::string::npos);
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"gap":"${data.spacing}"}}},"data":{"spacing":4}})") ==
      "{}");
  auto before_invalid_patch = instance.Render(390);
  assert(instance.UpdateData(R"({"spacing":"wrong"})").find("must be number") != std::string::npos);
  assert(instance.Render(390) == before_invalid_patch);
  TemplateAssembler custom;
  assert(
      custom.RegisterComponent(
          R"({"name":"BusinessBadge","props":{"label":"string","count":"number","active":"boolean"}})") ==
      "{}");
  assert(custom.RegisterComponent(R"({"name":"Button","props":{}})").find("already registered") !=
         std::string::npos);
  assert(
      custom.Load(
          R"({"template":{"root":{"id":"badge","type":"BusinessBadge","props":{"label":"${data.label}","count":"${data.count}","active":true},"style":{"height":24}}},"data":{"label":"Draft","count":2}})") ==
      "{}");
  auto custom_render = custom.Render(390);
  assert(custom_render.find("\"type\":\"BusinessBadge\"") != std::string::npos);
  assert(custom_render.find("\"props\":{\"active\":true,\"count\":2.0,\"label\":\"Draft\"}") !=
         std::string::npos);
  assert(custom.UpdateData(R"({"label":"Published"})") == "{}");
  assert(custom.Render(390).find("\"label\":\"Published\"") != std::string::npos);
  auto stable = custom.Render(390);
  assert(custom.UpdateData(R"({"count":"invalid"})").find("must be number") != std::string::npos);
  assert(custom.Render(390) == stable);
  assert(custom.RegisterComponent(R"({"name":"Late","props":{}})").find("before load") !=
         std::string::npos);
  TemplateAssembler catalog_badge;
  assert(IsCatalogPlatformComponent("CatalogBadge"));
  assert(CatalogPlatformPropType("CatalogBadge", "label") ==
         std::optional<std::string_view>("string"));
  assert(
      catalog_badge
          .Load(
              R"({"template":{"root":{"id":"badge","type":"CatalogBadge","props":{"label":"A"},"style":{"height":24}}},"data":{}})")
          .find("unsupported component") != std::string::npos);
  assert(catalog_badge.RegisterComponent(R"({"name":"CatalogBadge","props":{"label":"number"}})")
             .find("signature mismatch") != std::string::npos);
  assert(catalog_badge.RegisterComponent(R"({"name":"CatalogBadge","props":{"label":"string"}})") ==
         "{}");
  assert(
      catalog_badge.Load(
          R"({"template":{"root":{"id":"badge","type":"CatalogBadge","props":{"label":"${data.label}"},"style":{"height":24,"backgroundColor":"#112233"}}},"data":{"label":"A"}})") ==
      "{}");
  assert(catalog_badge.RenderTree().find("\"label\":\"A\"") != std::string::npos);
  assert(catalog_badge.UpdateData(R"({"label":"B"})") == "{}");
  assert(catalog_badge.RenderTree().find("\"label\":\"B\"") != std::string::npos);
  auto catalog_stable = catalog_badge.RenderTree();
  assert(catalog_badge.UpdateData(R"({"label":5})").find("must be string") != std::string::npos);
  assert(catalog_badge.RenderTree() == catalog_stable);
  TemplateAssembler catalog_container;
  assert(IsCatalogPlatformComponent("CatalogContainer"));
  assert(CatalogPlatformChildren("CatalogContainer"));
  assert(catalog_container.RegisterComponent(R"({"name":"CatalogContainer","props":{}})")
             .find("child contract mismatch") != std::string::npos);
  assert(catalog_container.RegisterComponent(
             R"({"name":"CatalogContainer","props":{},"children":true})") == "{}");
  assert(
      catalog_container.Load(
          R"({"template":{"root":{"id":"container","type":"CatalogContainer","children":[{"id":"child","type":"Text","props":{"text":"Nested"},"style":{"height":20}}]}},"data":{}})") ==
      "{}");
  assert(catalog_container.RenderTree().find("\"id\":\"child\"") != std::string::npos);
  TemplateAssembler composed;
  const char* reusable =
      R"({"template":{"components":{"HeadingBlock":{"props":{"label":"string","next":"string"},"root":{"id":"root","type":"Column","children":[{"id":"title","type":"Text","props":{"text":"${props.label}"},"style":{"height":20}},{"id":"button","type":"Button","props":{"text":"Change"},"events":{"press":{"action":"set","params":{"a":"${props.next}"}}}}]}}},"root":{"id":"page","type":"Column","children":[{"id":"first","type":"Component","component":"HeadingBlock","props":{"label":"${data.a}","next":"Updated"},"style":{"padding":4}},{"id":"second","type":"Component","component":"HeadingBlock","props":{"label":"${data.b}","next":"Other"}}]}},"data":{"a":"First","b":"Second"}})";
  assert(composed.Load(reusable) == "{}");
  auto composed_json = composed.Render(390);
  assert(composed_json.find("\"id\":\"first/title\"") != std::string::npos);
  assert(composed_json.find("\"id\":\"second/title\"") != std::string::npos);
  assert(composed_json.find("\"padding\":4") != std::string::npos);
  assert(composed_json.find("\"text\":\"First\"") != std::string::npos);
  assert(composed_json.find("\"text\":\"Second\"") != std::string::npos);
  auto first_button = composed_json.find("\"id\":\"first/button\"");
  assert(first_button != std::string::npos);
  auto action_start =
      composed_json.find("\"action\":\"", first_button) + std::string("\"action\":\"").size();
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
  TemplateAssembler recursive;
  assert(
      recursive
          .Load(
              R"({"template":{"components":{"Loop":{"root":{"id":"inner","type":"Component","component":"Loop"}}},"root":{"id":"outer","type":"Component","component":"Loop"}},"data":{}})")
          .find("recursive composite") != std::string::npos);
  TemplateAssembler nested;
  assert(
      nested.Load(
          R"({"template":{"components":{"Inner":{"props":{"label":"string"},"root":{"id":"root","type":"Text","props":{"text":"${props.label}"},"style":{"height":20}}},"Outer":{"props":{"label":"string"},"root":{"id":"root","type":"Column","children":[{"id":"inner","type":"Component","component":"Inner","props":{"label":"${props.label}"}}]}}},"root":{"id":"outer","type":"Component","component":"Outer","props":{"label":"${data.label}"}}},"data":{"label":"Nested"}})") ==
      "{}");
  assert(nested.Render(390).find("\"text\":\"Nested\"") != std::string::npos);
  assert(nested.UpdateData(R"({"label":"Forwarded"})") == "{}");
  assert(nested.Render(390).find("\"text\":\"Forwarded\"") != std::string::npos);
  std::cout
      << "PASS: typed component/property catalog, Yoga projection, dynamic validation rollback\n";
}
