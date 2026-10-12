#include <cassert>
#include <cmath>
#include <string>

#include "core/document/document.h"
#include "core/layout/yoga/yoga_layout_engine.h"

using namespace templatex;

int main() {
  ComponentNode root;
  root.id = "root";
  root.layout.width = 200;
  root.layout.height = 120;
  ComponentNode flow;
  flow.id = "flow";
  flow.layout.height = 20;
  ComponentNode mask;
  mask.id = "mask";
  mask.layout.absolute = true;
  mask.layout.inset = {10, 20, 30, 40};
  root.children = {flow, mask, flow};
  root.children[2].id = "following";
  YogaLayoutEngine yoga;
  LayoutResult result;
  assert(yoga.Layout(root, {200, NAN}, &result).ok());
  for (const auto& item : result.frames) {
    if (item.component_id == "mask") {
      assert(item.frame.x == 40 && item.frame.y == 10);
      assert(item.frame.width == 140 && item.frame.height == 80);
    }
    if (item.component_id == "following") assert(item.frame.y == 20);
  }
  TemplateDocument document;
  const std::string source =
      R"({"template":{"root":{"id":"root","type":"View","style":{"width":200,"height":120,"opacity":"${data.alpha}","backgroundColor":"#FFFFFFE6"},"children":[{"id":"mask","type":"View","style":{"position":"absolute","top":"${data.top}","left":40,"right":20,"bottom":30}}]}},"data":{"alpha":0.4,"top":10}})";
  assert(document.Load(source) == "{}");
  TemplateDocument::RenderCache cache;
  auto render = [&] { return document.PrepareRender(200)(nullptr, nullptr, cache); };
  render();
  const auto layouts = cache.layout_requests;
  const auto* retained = document.FindElement("mask");
  assert(document.UpdateData(R"({"alpha":0.8})") == "{}");
  render();
  assert(cache.layout_requests == layouts);
  assert(document.FindElement("mask") == retained);
  const auto stable = document.RenderTree();
  assert(document.UpdateData(R"({"alpha":2,"top":15})") != "{}");
  assert(document.RenderTree() == stable);
  assert(document.UpdateData(R"({"top":-5})") == "{}");
  render();
  assert(cache.layout_requests == layouts + 1);
  assert(
      document.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"width":200,"height":120}}},"data":{}})") ==
      "{}");
  assert(document.FindElement("root")->opacity == 1);
  assert(
      document.Load(
          R"({"template":{"root":{"id":"root","type":"View","style":{"position":"fixed"}}},"data":{}})") !=
      "{}");
}
