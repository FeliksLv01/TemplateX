#include <cmath>
#include <iostream>
#include <memory>

#include "core/public/templatex_engine.h"

namespace {

bool NearlyEqual(float left, float right) { return std::fabs(left - right) < 0.001F; }

}  // namespace

int main() {
  templatex::ComponentNode root{
      .id = "root",
      .type = templatex::ComponentType::kRow,
      .layout =
          {
              .width = 300.0F,
              .height = 80.0F,
              .flex_direction = templatex::FlexDirection::kRow,
          },
      .children =
          {
              templatex::ComponentNode{
                  .id = "fixed",
                  .type = templatex::ComponentType::kView,
                  .layout = {.width = 100.0F},
              },
              templatex::ComponentNode{
                  .id = "flex",
                  .type = templatex::ComponentType::kView,
                  .layout = {.flex_grow = 1.0F},
              },
          },
  };

  std::unique_ptr<templatex::Engine> engine = templatex::Engine::Create();
  templatex::LayoutResult result;
  templatex::Status status = engine->Layout(root, {.width = 300.0F, .height = 80.0F}, &result);
  if (!status.ok()) {
    std::cerr << status.message() << '\n';
    return 1;
  }
  if (result.frames.size() != 3 || !NearlyEqual(result.frames[1].frame.width, 100.0F) ||
      !NearlyEqual(result.frames[2].frame.x, 100.0F) ||
      !NearlyEqual(result.frames[2].frame.width, 200.0F)) {
    std::cerr << "unexpected Yoga layout result\n";
    return 2;
  }
  templatex::ComponentNode auto_root{
      .id = "auto-root",
      .type = templatex::ComponentType::kView,
      .layout = {.width = 200.0F, .height = 100.0F},
      .children = {templatex::ComponentNode{
          .id = "auto-child",
          .type = templatex::ComponentType::kView,
          .children = {templatex::ComponentNode{
              .id = "content",
              .type = templatex::ComponentType::kView,
              .layout = {.width = 80.0F, .height = 30.0F},
          }},
      }},
  };
  status = engine->Layout(auto_root, {.width = 200.0F, .height = 100.0F}, &result);
  if (!status.ok() || result.frames.size() != 3 ||
      !NearlyEqual(result.frames[1].frame.width, 200.0F) ||
      !NearlyEqual(result.frames[1].frame.height, 30.0F)) {
    std::cerr << "unexpected auto layout result: " << status.message()
              << " count=" << result.frames.size();
    for (const auto& frame : result.frames) {
      std::cerr << " " << frame.component_id << "=" << frame.frame.width << "x"
                << frame.frame.height;
    }
    std::cerr << '\n';
    return 3;
  }
  auto_root.children[0].layout.width = 50.0F;
  auto_root.children[0].layout.height = 60.0F;
  status = engine->Layout(auto_root, {.width = 200.0F, .height = 100.0F}, &result);
  if (!status.ok() || !NearlyEqual(result.frames[1].frame.width, 50.0F) ||
      !NearlyEqual(result.frames[1].frame.height, 60.0F)) {
    std::cerr << "unexpected fixed layout result\n";
    return 4;
  }
  auto_root.children[0].layout.width.reset();
  auto_root.children[0].layout.height.reset();
  status = engine->Layout(auto_root, {.width = 200.0F, .height = 100.0F}, &result);
  if (!status.ok() || !NearlyEqual(result.frames[1].frame.width, 200.0F) ||
      !NearlyEqual(result.frames[1].frame.height, 30.0F)) {
    std::cerr << "fixed dimensions did not return to auto\n";
    return 5;
  }
  templatex::ComponentNode ratio_root{
      .id = "ratio-root",
      .type = templatex::ComponentType::kView,
      .layout = {.width = 200.0F, .height = 200.0F},
      .children =
          {
              templatex::ComponentNode{.id = "view",
                                       .type = templatex::ComponentType::kView,
                                       .layout = {.width = 80.0F, .aspect_ratio = 2.0F}},
              templatex::ComponentNode{.id = "text",
                                       .type = templatex::ComponentType::kText,
                                       .layout = {.width = 60.0F, .aspect_ratio = 2.0F}},
              templatex::ComponentNode{.id = "image",
                                       .type = templatex::ComponentType::kImage,
                                       .layout = {.width = 100.0F, .aspect_ratio = 2.0F}},
          },
  };
  status = engine->Layout(ratio_root, {.width = 200.0F, .height = 200.0F}, &result);
  if (!status.ok() || result.frames.size() != 4 ||
      !NearlyEqual(result.frames[1].frame.height, 40.0F) ||
      !NearlyEqual(result.frames[2].frame.height, 30.0F) ||
      !NearlyEqual(result.frames[3].frame.height, 50.0F)) {
    std::cerr << "unexpected shared aspect ratio layout\n";
    return 6;
  }
  return 0;
}
