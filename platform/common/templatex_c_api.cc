#include "platform/common/templatex_c_api.h"

#include <memory>

#include "core/public/templatex_engine.h"
#include "core/document/document.h"
#include "core/a2ui/demo_surface.h"

struct TemplateXEngine {
  std::unique_ptr<templatex::Engine> implementation;
  templatex::TemplateDocument document;
  std::string response;
  bool active = false;
};

struct TemplateXA2UIProcessor {
  templatex::A2UIDemoSurface surface;
  std::string response;
  bool active = false;
};

namespace {
// Per-handle reentry guard, not a lock: hosts still serialize calls across threads.
// Returning a literal on rejection leaves the outer call's response untouched.
template <typename Handle, typename Operation>
const char* Call(Handle* handle, Operation operation) {
  if (handle->active) return "{\"error\":\"reentrant call on the same instance\"}";
  struct Scope {
    bool& active;
    explicit Scope(bool& value) : active(value) { active = true; }
    ~Scope() { active = false; }
  } scope(handle->active);
  handle->response = operation();
  return handle->response.c_str();
}
}

TemplateXA2UIProcessor* TemplateXA2UICreate(void) { return new TemplateXA2UIProcessor(); }
void TemplateXA2UIDestroy(TemplateXA2UIProcessor* processor) {
  if (processor && processor->active) return;
  delete processor;
}
const char* TemplateXA2UIApply(TemplateXA2UIProcessor* processor, const char* message) {
  if (!processor || !message) return "{\"error\":\"null argument\"}";
  return Call(processor, [&] { return processor->surface.Apply(message); });
}
const char* TemplateXA2UIEvent(TemplateXA2UIProcessor* processor, const char* component_id) {
  if (!processor || !component_id) return "{\"error\":\"null argument\"}";
  return Call(processor, [&] { return processor->surface.Event(component_id); });
}

const char* TemplateXGetVersion(void) { return "0.1.0"; }

TemplateXEngine* TemplateXEngineCreate(void) {
  auto engine = templatex::Engine::Create();
  if (engine == nullptr) {
    return nullptr;
  }
  return new TemplateXEngine{std::move(engine), {}, {}};
}

void TemplateXEngineDestroy(TemplateXEngine* engine) {
  if (engine && engine->active) return;
  delete engine;
}

const char* TemplateXLoad(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) return "{\"error\":\"null argument\"}";
  return Call(engine, [&] { return engine->document.Load(json); });
}
const char* TemplateXRegisterComponent(TemplateXEngine* engine, const char* manifest_json) {
  if (!engine || !manifest_json) return "{\"error\":\"null argument\"}";
  return Call(engine, [&] { return engine->document.RegisterComponent(manifest_json); });
}
const char* TemplateXDispatch(TemplateXEngine* engine, const char* id) {
  if (!engine || !id) return "{\"error\":\"null argument\"}";
  return Call(engine, [&] { return engine->document.Dispatch(id); });
}
const char* TemplateXRender(TemplateXEngine* engine, float width) {
  if (!engine) return "{\"error\":\"null argument\"}";
  return Call(engine, [&] { return engine->document.Render(width); });
}

const char* TemplateXRenderWithTextMeasurer(TemplateXEngine* engine, float width,
                                          TemplateXTextMeasurer measure, void* context) {
  if (!engine || !measure) return "{\"error\":\"null engine or text measurer\"}";
  return Call(engine, [&] { return engine->document.Render(width, measure, context); });
}

const char* TemplateXUpdateData(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) return "{\"error\":\"null argument\"}";
  return Call(engine, [&] { return engine->document.UpdateData(json); });
}
const char* TemplateXDispatchEvent(TemplateXEngine* engine, const char* handle, const char* json) {
  if (!engine || !handle || !json) return "{\"error\":\"null argument\"}";
  return Call(engine, [&] { return engine->document.Dispatch(handle, json); });
}
