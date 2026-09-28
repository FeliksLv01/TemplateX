#include "core/a2ui/demo_surface.h"
#include "core/document/document.h"
#include "platform/common/render_batch.h"
#include "platform/common/templatex_logging.h"

#include <emscripten/emscripten.h>
#include <string>

EM_JS(void, EmitHostLog, (int level, const char* message, size_t length), {
  try {
    const callback = Module['templatexLogCallback'];
    if (callback) callback(level, new TextDecoder('utf-8').decode(HEAPU8.subarray(message, message + length)));
  } catch (_) {
    // Host logging must not throw through WASM or recursively report itself.
  }
});

extern "C" EMSCRIPTEN_KEEPALIVE int TemplateXWebSetLogging(int enabled) {
  return TemplateXSetLogCallback(nullptr, enabled ? +[](void*, int level, const char* message, size_t length) {
    EmitHostLog(level, message, length);
  } : nullptr, nullptr);
}

namespace {
struct WebDocument {
  templatex::TemplateDocument document;
  std::string result;
};
struct A2UIHandle {
  templatex::A2UIDemoSurface surface;
  std::string result;
};
const char* Store(WebDocument* instance, std::string result) {
  instance->result = std::move(result);
  return instance->result.c_str();
}
}  // namespace

extern "C" EMSCRIPTEN_KEEPALIVE void* TemplateXWebTreeCreate() { return new WebDocument(); }
extern "C" EMSCRIPTEN_KEEPALIVE void TemplateXWebTreeDestroy(void* handle) { delete static_cast<WebDocument*>(handle); }
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeLoad(void* handle, const char* input) {
  auto* instance = static_cast<WebDocument*>(handle);
  return Store(instance, instance->document.Load(input ? input : ""));
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeRegisterComponent(void* handle, const char* manifest) {
  auto* instance = static_cast<WebDocument*>(handle);
  return Store(instance, instance->document.RegisterComponent(manifest ? manifest : ""));
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeUpdate(void* handle, const char* patch) {
  auto* instance = static_cast<WebDocument*>(handle);
  return Store(instance, instance->document.UpdateData(patch ? patch : ""));
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeDispatch(void* handle, const char* event, const char* payload) {
  auto* instance = static_cast<WebDocument*>(handle);
  return Store(instance, instance->document.Dispatch(event ? event : "", payload ? payload : "{}"));
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeRender(void* handle) {
  auto* instance = static_cast<WebDocument*>(handle);
  return Store(instance, instance->document.RenderTree());
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTakeMutations(void* handle) {
  auto* instance = static_cast<WebDocument*>(handle);
  try { return Store(instance, templatex::EncodeRenderBatch({instance->document.TakeMutations()})); }
  catch (...) { return Store(instance, "{\"error\":\"mutation encoding failed\"}"); }
}

extern "C" EMSCRIPTEN_KEEPALIVE void* TemplateXWebA2UICreate() { return new A2UIHandle(); }
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebA2UIApply(void* handle, const char* message) {
  auto* instance = static_cast<A2UIHandle*>(handle);
  instance->result = instance->surface.Apply(message ? message : "");
  return instance->result.c_str();
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebA2UIEvent(void* handle, const char* component_id) {
  auto* instance = static_cast<A2UIHandle*>(handle);
  instance->result = instance->surface.Event(component_id ? component_id : "");
  return instance->result.c_str();
}
extern "C" EMSCRIPTEN_KEEPALIVE void TemplateXWebA2UIDestroy(void* handle) { delete static_cast<A2UIHandle*>(handle); }
