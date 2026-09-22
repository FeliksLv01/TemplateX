#include "platform/common/templatex_c_api.h"

#include <memory>

#include "core/public/templatex_engine.h"
#include "core/document/card.h"

struct TemplateXEngine {
  std::unique_ptr<templatex::Engine> implementation;
  templatex::Card card;
  std::string response;
};

const char* TemplateXGetVersion(void) { return "0.1.0"; }

TemplateXEngine* TemplateXEngineCreate(void) {
  auto engine = templatex::Engine::Create();
  if (engine == nullptr) {
    return nullptr;
  }
  return new TemplateXEngine{.implementation = std::move(engine)};
}

void TemplateXEngineDestroy(TemplateXEngine* engine) { delete engine; }

const char* TemplateXLoad(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) return "{\"error\":\"null argument\"}";
  engine->response = engine->card.Load(json);
  return engine->response.c_str();
}
const char* TemplateXDispatch(TemplateXEngine* engine, const char* id) {
  if (!engine || !id) return "{\"error\":\"null argument\"}";
  engine->response = engine->card.Dispatch(id);
  return engine->response.c_str();
}
const char* TemplateXRender(TemplateXEngine* engine, float width) {
  if (!engine) return "{\"error\":\"null argument\"}";
  engine->response = engine->card.Render(width);
  return engine->response.c_str();
}

const char* TemplateXRenderWithTextMeasurer(TemplateXEngine* engine, float width,
                                          TemplateXTextMeasurer measure, void* context) {
  if (!engine || !measure) return "{\"error\":\"null engine or text measurer\"}";
  engine->response = engine->card.Render(width, measure, context);
  return engine->response.c_str();
}

const char* TemplateXUpdateData(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) return "{\"error\":\"null argument\"}";
  engine->response = engine->card.UpdateData(json);
  return engine->response.c_str();
}
const char* TemplateXDispatchEvent(TemplateXEngine* engine, const char* handle, const char* json) {
  if (!engine || !handle || !json) return "{\"error\":\"null argument\"}";
  engine->response = engine->card.Dispatch(handle, json);
  return engine->response.c_str();
}
