#include "platform/common/templatex_c_api.h"

#include <memory>

#include "core/public/templatex_engine.h"
#include "core/document/document.h"
#include "core/a2ui/demo_surface.h"

struct TemplateXEngine {
  std::unique_ptr<templatex::Engine> implementation;
  templatex::TemplateDocument document;
  std::string response;
};

struct TemplateXA2UIProcessor {
  templatex::A2UIDemoSurface surface;
  std::string response;
};

TemplateXA2UIProcessor* TemplateXA2UICreate(void) { return new TemplateXA2UIProcessor(); }
void TemplateXA2UIDestroy(TemplateXA2UIProcessor* processor) { delete processor; }
const char* TemplateXA2UIApply(TemplateXA2UIProcessor* processor, const char* message) {
  if (!processor || !message) return "{\"error\":\"null argument\"}";
  processor->response = processor->surface.Apply(message);
  return processor->response.c_str();
}
const char* TemplateXA2UIEvent(TemplateXA2UIProcessor* processor, const char* component_id) {
  if (!processor || !component_id) return "{\"error\":\"null argument\"}";
  processor->response = processor->surface.Event(component_id);
  return processor->response.c_str();
}

const char* TemplateXGetVersion(void) { return "0.1.0"; }

TemplateXEngine* TemplateXEngineCreate(void) {
  auto engine = templatex::Engine::Create();
  if (engine == nullptr) {
    return nullptr;
  }
  return new TemplateXEngine{std::move(engine), {}, {}};
}

void TemplateXEngineDestroy(TemplateXEngine* engine) { delete engine; }

const char* TemplateXLoad(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) return "{\"error\":\"null argument\"}";
  engine->response = engine->document.Load(json);
  return engine->response.c_str();
}
const char* TemplateXRegisterComponent(TemplateXEngine* engine, const char* manifest_json) {
  if (!engine || !manifest_json) return "{\"error\":\"null argument\"}";
  engine->response = engine->document.RegisterComponent(manifest_json);
  return engine->response.c_str();
}
const char* TemplateXDispatch(TemplateXEngine* engine, const char* id) {
  if (!engine || !id) return "{\"error\":\"null argument\"}";
  engine->response = engine->document.Dispatch(id);
  return engine->response.c_str();
}
const char* TemplateXRender(TemplateXEngine* engine, float width) {
  if (!engine) return "{\"error\":\"null argument\"}";
  engine->response = engine->document.Render(width);
  return engine->response.c_str();
}

const char* TemplateXRenderWithTextMeasurer(TemplateXEngine* engine, float width,
                                          TemplateXTextMeasurer measure, void* context) {
  if (!engine || !measure) return "{\"error\":\"null engine or text measurer\"}";
  engine->response = engine->document.Render(width, measure, context);
  return engine->response.c_str();
}

const char* TemplateXUpdateData(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) return "{\"error\":\"null argument\"}";
  engine->response = engine->document.UpdateData(json);
  return engine->response.c_str();
}
const char* TemplateXDispatchEvent(TemplateXEngine* engine, const char* handle, const char* json) {
  if (!engine || !handle || !json) return "{\"error\":\"null argument\"}";
  engine->response = engine->document.Dispatch(handle, json);
  return engine->response.c_str();
}
