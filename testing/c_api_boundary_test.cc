#include <cassert>
#include <memory>
#include <stdexcept>
#include <string>

#include "platform/common/templatex_c_api.h"

int main() {
  std::unique_ptr<TemplateXEngine, decltype(&TemplateXEngineDestroy)> engine(
      TemplateXEngineCreate(), TemplateXEngineDestroy);
  assert(engine);
  assert(std::string(TemplateXUpdateTheme(nullptr, "{}")).find("null argument") !=
         std::string::npos);
  assert(std::string(TemplateXUpdateTheme(engine.get(), nullptr)).find("null argument") !=
         std::string::npos);
  assert(std::string(TemplateXUpdateTheme(engine.get(), R"({"color":{},"font":{}})")) == "{}");
  assert(std::string(TemplateXSetListWindow(nullptr, "missing", 0, 1)).find("null argument") !=
         std::string::npos);
  assert(
      std::string(TemplateXLoad(
          engine.get(),
          R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"${data.text}"}}},"data":{"text":"before"}})")) ==
      "{}");
  struct Measurement {
    bool fail = false;
    int calls = 0;
  } state;
  auto measure = [](void* context, const char*, float, int, float, int, float* w, float* h) {
    auto& state = *static_cast<Measurement*>(context);
    ++state.calls;
    *w = 90;
    *h = 30;
    // Even partially written outputs must be rejected if the callback throws.
    if (state.fail) throw std::runtime_error("host measurement failed");
  };
  auto render = [&] {
    return std::string(TemplateXRenderWithTextMeasurer(engine.get(), 320, measure, &state));
  };
  assert(render().find("\"height\":30") != std::string::npos);
  assert(std::string(TemplateXUpdateData(engine.get(), R"({"text":"after"})")) == "{}");
  assert(std::string(TemplateXSetListWindow(engine.get(), "text", 0, 1))
             .find("unknown virtual list") != std::string::npos);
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

  struct Reentry {
    TemplateXEngine* engine;
    int calls = 0;
  } reentry{engine.get()};
  auto reentrant_measure = [](void* context, const char*, float, int, float, int, float* w,
                              float* h) {
    auto& state = *static_cast<Reentry*>(context);
    ++state.calls;
    auto rejected = [](const char* result) {
      assert(std::string(result).find("reentrant") != std::string::npos);
    };
    rejected(TemplateXLoad(state.engine, "{}"));
    rejected(TemplateXUpdateData(state.engine, R"({"text":"must not publish"})"));
    rejected(TemplateXUpdateTheme(state.engine, R"({"color":{},"font":{}})"));
    rejected(TemplateXSetListWindow(state.engine, "text", 0, 1));
    rejected(TemplateXRegisterComponent(state.engine, "{}"));
    rejected(TemplateXDispatch(state.engine, "invalid"));
    rejected(TemplateXDispatchEvent(state.engine, "invalid", "{}"));
    rejected(TemplateXRender(state.engine, 320));
    TemplateXEngineDestroy(state.engine);  // Ignored until this outer call returns.
    *w = 90;
    *h = 40;
  };
  const std::string after_reentry =
      TemplateXRenderWithTextMeasurer(engine.get(), 320, reentrant_measure, &reentry);
  assert(reentry.calls > 0 && after_reentry.find("after") != std::string::npos);
  assert(after_reentry.find("must not publish") == std::string::npos);
  assert(after_reentry.find("\"height\":40") != std::string::npos);

  // Error logging is another synchronous host callback inside a public call.
  assert(TemplateXSetLogCallback(
      &reentry,
      [](void* context, int, const char*, size_t) {
        auto& state = *static_cast<Reentry*>(context);
        ++state.calls;
        assert(std::string(TemplateXUpdateData(state.engine, "{}")).find("reentrant") !=
               std::string::npos);
        TemplateXEngineDestroy(state.engine);
        // A separate handle is allowed; this is not a process-wide busy flag.
        auto* other = TemplateXEngineCreate();
        assert(other);
        assert(std::string(TemplateXLoad(
                   other, R"({"template":{"root":{"id":"root","type":"View"}},"data":{}})")) ==
               "{}");
        TemplateXEngineDestroy(other);
      },
      nullptr));
  const auto before_log = reentry.calls;
  assert(std::string(TemplateXLoad(engine.get(), "{")).find("invalid JSON") != std::string::npos);
  assert(reentry.calls == before_log + 1);
  assert(TemplateXSetLogCallback(nullptr, nullptr, nullptr));
  assert(std::string(TemplateXUpdateData(engine.get(), R"({"text":"still alive"})")) == "{}");
  // unique_ptr now destroys the original handle outside any active call.
}
