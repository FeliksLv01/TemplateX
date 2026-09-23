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
  return 0;
}
