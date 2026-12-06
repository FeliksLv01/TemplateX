#include <cassert>
#include <cmath>
#include <map>
#include <string>

#include "core/layout/yoga/yoga_layout_engine.h"
#include "core/renderer/template_assembler.h"

using namespace templatex;

namespace {
void Equivalent(const ComponentNode& root, const LayoutResult& actual, Size size = {300, NAN}) {
  YogaLayoutEngine reference;
  LayoutResult expected;
  assert(reference.Layout(root, size, &expected).ok());
  assert(expected.frames.size() == actual.frames.size());
  for (size_t i = 0; i < expected.frames.size(); ++i) {
    const auto& a = actual.frames[i];
    const auto& b = expected.frames[i];
    assert(a.component_id == b.component_id);
    assert(std::abs(a.frame.x - b.frame.x) < .001f && std::abs(a.frame.y - b.frame.y) < .001f);
    assert(std::abs(a.frame.width - b.frame.width) < .001f &&
           std::abs(a.frame.height - b.frame.height) < .001f);
  }
}

ComponentNode Leaf(std::string id, float height = 20) {
  ComponentNode node;
  node.id = std::move(id);
  node.layout.height = height;
  return node;
}
}  // namespace

int main() {
  YogaLayoutEngine engine;
  ComponentNode root;
  root.id = "root";
  root.layout.width = 300;
  root.children = {Leaf("a"), Leaf("b")};
  LayoutResult result;
  auto run = [&] {
    assert(engine.Layout(root, {300, NAN}, &result).ok());
    Equivalent(root, result);
  };
  run();
  assert(engine.statistics().created == 3 && engine.statistics().layouts == 1);
  run();
  assert(engine.statistics().created == 3 && engine.statistics().layouts == 1);
  root.children[0].layout.width = 50;
  root.children[0].layout.padding = 4;
  root.children[0].layout.min_width = 80;
  run();
  root.children[0].layout.width.reset();
  root.children[0].layout.min_width.reset();
  root.children[0].layout.padding = 0;
  run();
  assert(result.frames[1].frame.width == 300);
  std::swap(root.children[0], root.children[1]);
  run();
  assert(engine.statistics().created == 3 && engine.statistics().removed == 0);
  auto moved = root.children.back();
  root.children.pop_back();
  root.children[0].children.push_back(moved);
  run();
  assert(engine.statistics().created == 3);
  // Ancestor inversion must detach both old relationships before attaching.
  ComponentNode inverted = root.children[0].children[0];
  root.children[0].children.clear();
  inverted.children.push_back(root);
  root = std::move(inverted);
  run();
  assert(engine.statistics().created == 3);
  root.children.clear();
  run();
  assert(engine.statistics().removed == 2);
  root.type = ComponentType::kImage;
  run();
  assert(engine.statistics().created == 4 && engine.statistics().removed == 3);
  root.type = ComponentType::kCustom;
  root.custom_type = "A";
  run();
  root.custom_type = "B";
  run();
  assert(engine.statistics().created == 6 && engine.statistics().removed == 5);
  // Invalid input leaves both output and the retained tree usable.
  auto before = engine.statistics();
  auto valid = root;
  root.children.push_back(root);
  assert(!engine.Layout(root, {300, NAN}, &result).ok());
  assert(engine.statistics().created == before.created &&
         engine.statistics().layouts == before.layouts);
  root = valid;
  run();

  YogaLayoutEngine measured;
  int a_calls = 0;
  int b_calls = 0;
  ComponentNode texts;
  texts.id = "texts";
  texts.layout.width = 300;
  auto a = Leaf("a");
  auto b = Leaf("b");
  a.layout.height.reset();
  b.layout.height.reset();
  a.measure_input = "one";
  b.measure_input = "unchanged";
  a.measure = [&](float, MeasureMode, float, MeasureMode) {
    ++a_calls;
    return MeasuredSize{50, 20};
  };
  b.measure = [&](float, MeasureMode, float, MeasureMode) {
    ++b_calls;
    return MeasuredSize{60, 20};
  };
  texts.children = {a, b};
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  int first_a = a_calls;
  int first_b = b_calls;
  assert(first_a > 0 && first_b > 0);
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  assert(a_calls == first_a && b_calls == first_b && measured.statistics().layouts == 1);
  texts.children[0].measure_input = "two";
  texts.children[0].measure = [&](float, MeasureMode, float, MeasureMode) {
    ++a_calls;
    return MeasuredSize{80, 40};
  };
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  assert(a_calls > first_a && b_calls == first_b && measured.statistics().created == 3);
  assert(result.frames[2].frame.y == 40);
  Equivalent(texts, result);
  std::swap(texts.children[0], texts.children[1]);
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  Equivalent(texts, result);
  assert(measured.statistics().created == 3);
  std::swap(texts.children[0], texts.children[1]);
  // A rejected native measurement cannot poison the retry cache.
  texts.children[0].measure_input = "bad";
  texts.children[0].measure = [](float, MeasureMode, float, MeasureMode) {
    return MeasuredSize{NAN, 0};
  };
  auto old_height = result.frames[0].frame.height;
  assert(!measured.Layout(texts, {300, NAN}, &result).ok());
  assert(result.frames[0].frame.height == old_height);
  texts.children[0].measure = [](float, MeasureMode, float, MeasureMode) {
    return MeasuredSize{80, 30};
  };
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  assert(result.frames[0].frame.height == 50);
  // Removing/adding a measurer must invalidate even if style is unchanged.
  texts.children[0].measure = {};
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  Equivalent(texts, result);
  texts.children[0] = a;
  assert(measured.Layout(texts, {300, NAN}, &result).ok());
  Equivalent(texts, result);
  texts.layout.width = 200;
  assert(measured.Layout(texts, {200, NAN}, &result).ok());
  Equivalent(texts, result, {200, NAN});
  // An opaque callback has no equality contract: conservatively remeasure it.
  texts.children[0].measure_input.reset();
  assert(measured.Layout(texts, {200, NAN}, &result).ok());
  auto opaque_calls = a_calls;
  assert(measured.Layout(texts, {200, NAN}, &result).ok());
  assert(a_calls > opaque_calls);

  // Production Document path: only the changed text is remeasured, including
  // whole candidate reconstruction for a composition. Input tasks own values.
  TemplateAssembler instance;
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"a","type":"Text","props":{"text":"${data.a}"}},{"id":"b","type":"Text","props":{"text":"stable"}},{"id":"image","type":"Image","props":{"url":"${data.url}"},"style":{"height":20}}]}},"data":{"a":"one","url":"x"}})") ==
      "{}");
  std::map<std::string, int> calls;
  auto measure = [](void* context, const char* input, float, int, float, int, float* w, float* h) {
    ++(*static_cast<std::map<std::string, int>*>(context))[input];
    *w = 40;
    *h = 20;
  };
  TemplateAssembler::RenderCache cache;
  auto render = [&] {
    auto output = instance.PrepareRender(300)(measure, &calls, cache);
    assert(output.find("error") == std::string::npos);
  };
  render();
  auto initial = calls;
  const auto initial_prepared_nodes = cache.prepared_layout_nodes;
  const auto initial_layout_requests = cache.layout_requests;
  assert(instance.UpdateData(R"({"url":"y"})") == "{}");
  render();
  assert(calls == initial);
  assert(cache.prepared_layout_nodes == initial_prepared_nodes &&
         cache.layout_requests == initial_layout_requests);
  TemplateAssembler paint_only;
  assert(
      paint_only.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"width":200,"height":60,"backgroundColor":"${data.background}","borderWidth":2,"borderColor":"${data.border}"}}},"data":{"background":"#ffffff","border":"#000000"}})") ==
      "{}");
  TemplateAssembler::RenderCache paint_cache;
  auto paint_render = [&] { return paint_only.PrepareRender(300)(nullptr, nullptr, paint_cache); };
  assert(paint_render().find("\"backgroundColor\":\"#ffffff\"") != std::string::npos);
  const auto paint_layouts = paint_cache.layout_requests;
  const auto paint_preparations = paint_cache.prepared_layout_nodes;
  assert(paint_only.UpdateData(R"({"background":"#ff0000","border":"#00ff00"})") == "{}");
  auto painted_view = paint_render();
  assert(painted_view.find("\"backgroundColor\":\"#ff0000\"") != std::string::npos);
  assert(paint_only.RenderTree().find("\"borderColor\":\"#00ff00\"") != std::string::npos);
  assert(paint_cache.layout_requests == paint_layouts &&
         paint_cache.prepared_layout_nodes == paint_preparations);
  assert(instance.UpdateData(R"({"a":"two"})") == "{}");
  render();
  assert(calls.size() == 3);
  for (const auto& [input, count] : initial) {
    assert(calls.at(input) == count);
  }
  // Each task transfers its dirty work in Engine order; a later paint-only
  // task uses the frames produced by the preceding size change.
  TemplateAssembler queued;
  assert(
      queued.Load(
          R"({"template":{"root":{"id":"image","type":"Image","props":{"url":"${data.url}"},"style":{"height":"${data.height}"}}},"data":{"url":"a","height":20}})") ==
      "{}");
  TemplateAssembler::RenderCache queued_cache;
  auto first_task = queued.PrepareRender(300);
  assert(queued.UpdateData(R"({"height":60})") == "{}");
  auto size_task = queued.PrepareRender(300);
  assert(queued.UpdateData(R"({"url":"c"})") == "{}");
  auto paint_task = queued.PrepareRender(300);
  assert(first_task(nullptr, nullptr, queued_cache).find("\"height\":20") != std::string::npos);
  assert(size_task(nullptr, nullptr, queued_cache).find("\"height\":60") != std::string::npos);
  auto queued_preparations = queued_cache.prepared_layout_nodes;
  auto painted = paint_task(nullptr, nullptr, queued_cache);
  assert(painted.find("\"height\":60") != std::string::npos &&
         painted.find("\"url\":\"c\"") != std::string::npos);
  assert(queued_cache.prepared_layout_nodes == queued_preparations);
  // An invalid width is rejected before consuming the pending dirty work.
  assert(queued.UpdateData(R"({"height":80})") == "{}");
  assert(queued.PrepareRender(0)(nullptr, nullptr, queued_cache).find("error") !=
         std::string::npos);
  assert(queued.FindElement("image")->NeedsLayout());
  assert(queued.PrepareRender(300)(nullptr, nullptr, queued_cache).find("\"height\":80") !=
         std::string::npos);
  auto before_bad_data = queued_cache.layout_requests;
  assert(queued.UpdateData(R"({"height":"bad","url":"invalid"})") != "{}");
  assert(!queued.FindElement("image")->NeedsLayout());
  assert(queued.PrepareRender(300)(nullptr, nullptr, queued_cache).find("\"url\":\"c\"") !=
         std::string::npos);
  assert(queued_cache.layout_requests == before_bad_data);

  TemplateAssembler list;
  assert(
      list.Load(
          R"({"template":{"root":{"id":"list","type":"List","props":{"items":"${data.items}"},"template":{"id":"item","type":"View","style":{"height":"${item.height}"}}}},"data":{"items":[{"id":"a","height":20},{"id":"b","height":30}]}})") ==
      "{}");
  TemplateAssembler::RenderCache list_cache;
  auto list_mount = list.PrepareRender(300);
  assert(list.UpdateData(R"({"items":[{"id":"b","height":30},{"id":"c","height":40}]})") == "{}");
  auto list_structure = list.PrepareRender(300);
  assert(list.UpdateData(
             R"({"items":[{"id":"b","height":30,"unused":1},{"id":"c","height":40}]})") == "{}");
  auto list_unchanged = list.PrepareRender(300);
  assert(list_mount(nullptr, nullptr, list_cache).find("\"height\":50") != std::string::npos);
  auto structured = list_structure(nullptr, nullptr, list_cache);
  assert(structured.find("list/a/item") == std::string::npos);
  assert(structured.find("list/b/item") < structured.find("list/c/item"));
  assert(structured.find("\"height\":70") != std::string::npos);
  auto structure_prepared = list_cache.prepared_layout_nodes;
  assert(list_unchanged(nullptr, nullptr, list_cache).find("\"height\":70") != std::string::npos);
  assert(list_cache.prepared_layout_nodes == structure_prepared);

  TemplateAssembler retry;
  assert(
      retry.Load(
          R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"${data.text}"}}},"data":{"text":"one"}})") ==
      "{}");

  struct Measurement {
    bool fail = false;
    int calls = 0;
    float height = 20;
  } measurement;

  auto retry_measure = [](void* context, const char*, float, int, float, int, float* w, float* h) {
    auto& state = *static_cast<Measurement*>(context);
    ++state.calls;
    *w = state.fail ? NAN : 50;
    *h = state.height;
  };
  TemplateAssembler::RenderCache retry_cache;
  assert(retry.PrepareRender(300)(retry_measure, &measurement, retry_cache).find("\"height\":20") !=
         std::string::npos);
  assert(retry.UpdateData(R"({"text":"two"})") == "{}");
  measurement.fail = true;
  assert(retry.PrepareRender(300)(retry_measure, &measurement, retry_cache).find("error") !=
         std::string::npos);
  assert(!retry_cache.layout_valid);
  assert(!retry.FindElement("text")->NeedsLayout());
  measurement.fail = false;
  measurement.height = 40;
  assert(retry.PrepareRender(300)(retry_measure, &measurement, retry_cache).find("\"height\":40") !=
         std::string::npos);
  assert(retry_cache.layout_valid);
  auto retry_count = retry_cache.layout_requests;
  // Resize and provider changes independently force preparation without a
  // node dirty flag; the provider's input stays owned by the layout runner.
  assert(retry.PrepareRender(200)(retry_measure, &measurement, retry_cache).find("error") ==
         std::string::npos);
  assert(retry_cache.layout_requests == retry_count + 1);
  Measurement other{false, 0, 70};
  assert(retry.PrepareRender(200)(retry_measure, &other, retry_cache).find("\"height\":70") !=
         std::string::npos);
  assert(other.calls > 0);
  TemplateAssembler composed;
  assert(
      composed.Load(
          R"({"template":{"components":{"Label":{"props":{"text":"string"},"root":{"id":"text","type":"Text","props":{"text":"${props.text}"}}}},"root":{"id":"root","type":"Column","children":[{"id":"a","type":"Component","component":"Label","props":{"text":"${data.a}"}},{"id":"b","type":"Component","component":"Label","props":{"text":"stable"}}]}},"data":{"a":"one"}})") ==
      "{}");
  TemplateAssembler::RenderCache composition_cache;
  calls.clear();
  assert(composed.PrepareRender(300)(measure, &calls, composition_cache).find("error") ==
         std::string::npos);
  initial = calls;
  auto composition_requests = composition_cache.layout_requests;
  assert(composed.UpdateData(R"({"unused":1})") == "{}");
  assert(composed.PrepareRender(300)(measure, &calls, composition_cache).find("error") ==
         std::string::npos);
  assert(composition_cache.layout_requests == composition_requests && calls == initial);
  assert(composed.UpdateData(R"({"a":"two"})") == "{}");
  assert(composed.PrepareRender(300)(measure, &calls, composition_cache).find("error") ==
         std::string::npos);
  assert(calls.size() == 3);
  for (const auto& [input, count] : initial) {
    assert(calls.at(input) == count);
  }
}
