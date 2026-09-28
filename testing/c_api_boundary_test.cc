#include "platform/common/templatex_c_api.h"

#include <cassert>
#include <memory>
#include <stdexcept>
#include <string>

int main() {
  std::unique_ptr<TemplateXEngine, decltype(&TemplateXEngineDestroy)> engine(
      TemplateXEngineCreate(), TemplateXEngineDestroy);
  assert(engine);
  assert(std::string(TemplateXLoad(engine.get(), R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"${data.text}"}}},"data":{"text":"before"}})")) == "{}");
  struct Measurement { bool fail = false; int calls = 0; } state;
  auto measure = [](void* context, const char*, float, int, float, int, float* w, float* h) {
    auto& state = *static_cast<Measurement*>(context);
    ++state.calls;
    *w = 90; *h = 30;
    // Even partially written outputs must be rejected if the callback throws.
    if (state.fail) throw std::runtime_error("host measurement failed");
  };
  auto render = [&] { return std::string(TemplateXRenderWithTextMeasurer(engine.get(), 320, measure, &state)); };
  assert(render().find("\"height\":30") != std::string::npos);
  assert(std::string(TemplateXUpdateData(engine.get(), R"({"text":"after"})")) == "{}");
  state.fail = true;
  for (int i = 0; i < 2; ++i) {
    const auto calls = state.calls;
    const auto failed = render();
    assert(failed.find("error") != std::string::npos);
    assert(failed.find("\"nodes\"") == std::string::npos);
    assert(state.calls > calls);
  }
  state.fail = false;
  const auto recovered = render();
  assert(recovered.find("error") == std::string::npos);
  assert(recovered.find("after") != std::string::npos);
  assert(recovered.find("\"height\":30") != std::string::npos);
}
