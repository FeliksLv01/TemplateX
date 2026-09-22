#include "core/public/templatex_engine.h"
#include "platform/apple/templatex_swift.h"

#include <cassert>
#include <iostream>
#include <type_traits>

// Keep both interfaces in one translation unit to catch name/ODR collisions.
static_assert(!std::is_same_v<templatex::Runtime, templatex::LayoutRuntime>);

int main() {
  for (int i = 0; i < 100; ++i) {
    templatex::Runtime runtime;
    assert(runtime.load(R"({"template":{"root":{"id":"label","type":"Text","props":{"text":"${data.title}"}}},"data":{"title":"initial"}})") == "{}");
    auto retained = runtime;
    assert(retained.updateData(R"({"title":"updated"})") == "{}");
    assert(runtime.renderMeasured(390, [](void*, const char*, float, int, float, int, float* w, float* h) { *w = 80; *h = 20; }).find("updated") != std::string::npos);
    assert(runtime.render(0).find("error") != std::string::npos);
    auto engine = templatex::Engine::Create();
    assert(engine);
  }
  std::cout << "PASS: runtime interfaces coexist, shared ownership and 100 destruction cycles\n";
}
