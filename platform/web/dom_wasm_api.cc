#include "core/a2ui/demo_surface.h"
#include "core/renderer/template_assembler.h"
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
struct WebTemplateAssembler {
  templatex::TemplateAssembler instance;
  std::string result;
  bool active = false;
};
struct A2UIHandle {
  templatex::A2UIDemoSurface surface;
  std::string result;
  bool active = false;
};
template <typename Instance, typename Operation>
const char* Call(Instance* instance, Operation operation) {
  if (!instance) return "{\"error\":\"null instance\"}";
  if (instance->active) return "{\"error\":\"reentrant WASM call\"}";
  struct Scope { bool& active; ~Scope() { active = false; } } scope{instance->active};
  instance->active = true;
  try {
    instance->result = operation();
    return instance->result.c_str();
  } catch (...) { return "{\"error\":\"internal WASM failure; dispose this instance\"}"; }
}
}  // namespace

extern "C" EMSCRIPTEN_KEEPALIVE void* TemplateXWebTreeCreate() {
  try { return new WebTemplateAssembler(); } catch (...) { return nullptr; }
}
extern "C" EMSCRIPTEN_KEEPALIVE void TemplateXWebTreeDestroy(void* handle) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  if (instance && instance->active) return;
  delete instance;
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeLoad(void* handle, const char* input) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  return Call(instance, [&] { return instance->instance.Load(input ? input : ""); });
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeRegisterComponent(void* handle, const char* manifest) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  return Call(instance, [&] { return instance->instance.RegisterComponent(manifest ? manifest : ""); });
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeUpdate(void* handle, const char* patch) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  return Call(instance, [&] { return instance->instance.UpdateData(patch ? patch : ""); });
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeDispatch(void* handle, const char* event, const char* payload) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  return Call(instance, [&] { return instance->instance.Dispatch(event ? event : "", payload ? payload : "{}"); });
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTreeRender(void* handle) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  return Call(instance, [&] { return instance->instance.RenderTree(); });
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebTakeMutations(void* handle) {
  auto* instance = static_cast<WebTemplateAssembler*>(handle);
  return Call(instance, [&] { return templatex::EncodeRenderBatch({instance->instance.TakeMutations()}); });
}

extern "C" EMSCRIPTEN_KEEPALIVE void* TemplateXWebA2UICreate() {
  try { return new A2UIHandle(); } catch (...) { return nullptr; }
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebA2UIApply(void* handle, const char* message) {
  auto* instance = static_cast<A2UIHandle*>(handle);
  return Call(instance, [&] { return instance->surface.Apply(message ? message : ""); });
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXWebA2UIEvent(void* handle, const char* component_id) {
  auto* instance = static_cast<A2UIHandle*>(handle);
  return Call(instance, [&] { return instance->surface.Event(component_id ? component_id : ""); });
}
extern "C" EMSCRIPTEN_KEEPALIVE void TemplateXWebA2UIDestroy(void* handle) {
  auto* instance = static_cast<A2UIHandle*>(handle);
  if (instance && instance->active) return;
  delete instance;
}
