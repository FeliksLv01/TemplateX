#include <iostream>

#include "core/public/templatex_engine.h"

int main() {
  templatex::ComponentNode root{
      .id = "root",
      .type = templatex::ComponentType::kColumn,
      .layout = {.width = 320.0F, .height = 120.0F},
      .children =
          {
              templatex::ComponentNode{
                  .id = "title",
                  .type = templatex::ComponentType::kText,
                  .layout = {.height = 40.0F},
              },
              templatex::ComponentNode{
                  .id = "content",
                  .type = templatex::ComponentType::kView,
                  .layout = {.flex_grow = 1.0F},
              },
          },
  };

  std::unique_ptr<templatex::Engine> engine = templatex::Engine::Create();
  templatex::LayoutResult result;
  templatex::Status status = engine->Layout(root, {.width = 320.0F, .height = 120.0F}, &result);
  if (!status.ok()) {
    std::cerr << status.message() << '\n';
    return 1;
  }
  for (const templatex::LayoutFrame& item : result.frames) {
    std::cout << item.component_id << ": " << item.frame.x << ',' << item.frame.y << ' '
              << item.frame.width << 'x' << item.frame.height << '\n';
  }
  return 0;
}
