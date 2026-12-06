#include "platform/common/templatex_c_api.h"

#include <memory>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "core/a2ui/demo_surface.h"
#include "core/binary/binary_template.h"
#include "core/renderer/template_assembler.h"

struct TemplateXEngine {
  templatex::TemplateAssembler assembler;
  std::string binary;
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
  if (handle->active) {
    return "{\"error\":\"reentrant call on the same instance\"}";
  }

  struct Scope {
    bool& active;

    explicit Scope(bool& value) : active(value) { active = true; }

    ~Scope() { active = false; }
  } scope(handle->active);

  try {
    handle->response = operation();
    return handle->response.c_str();
  } catch (...) {
    // Do not allocate or invoke host code while reporting a boundary failure.
    return "{\"error\":\"internal C API failure; destroy this instance\"}";
  }
}
}  // namespace

TemplateXA2UIProcessor* TemplateXA2UICreate(void) {
  try {
    return new TemplateXA2UIProcessor();
  } catch (...) {
    return nullptr;
  }
}

void TemplateXA2UIDestroy(TemplateXA2UIProcessor* processor) {
  if (processor && processor->active) {
    return;
  }
  delete processor;
}

const char* TemplateXA2UIApply(TemplateXA2UIProcessor* processor, const char* message) {
  if (!processor || !message) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(processor, [&] { return processor->surface.Apply(message); });
}

const char* TemplateXA2UIEvent(TemplateXA2UIProcessor* processor, const char* component_id) {
  if (!processor || !component_id) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(processor, [&] { return processor->surface.Event(component_id); });
}

const char* TemplateXGetVersion(void) { return "0.1.0"; }

TemplateXEngine* TemplateXEngineCreate(void) {
  try {
    return new TemplateXEngine();
  } catch (...) {
    return nullptr;
  }
}

void TemplateXEngineDestroy(TemplateXEngine* engine) {
  if (engine && engine->active) {
    return;
  }
  delete engine;
}

const char* TemplateXLoad(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.Load(json); });
}

const char* TemplateXLoadBinary(TemplateXEngine* engine, const void* bytes, size_t size,
                                const char* data) {
  if (!engine || !bytes || !data) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] {
    return engine->assembler.LoadBinary({static_cast<const char*>(bytes), size}, data);
  });
}

int TemplateXValidateBinary(const void* bytes, size_t size) {
  try {
    return bytes && templatex::ValidateBinaryTemplate({static_cast<const char*>(bytes), size}).ok();
  } catch (...) {
    return 0;
  }
}

const char* TemplateXCompileTemplateToBinary(TemplateXEngine* engine, const char* json,
                                             const void** bytes, size_t* size) {
  return TemplateXCompileTemplateToBinaryCached(engine, json, nullptr, bytes, size);
}

const char* TemplateXCompileTemplateToBinaryCached(TemplateXEngine* engine, const char* json,
                                                   const char* directory, const void** bytes,
                                                   size_t* size) {
  if (!engine || !bytes || !size || !json) {
    return "{\"error\":\"invalid binary compiler argument\"}";
  }
  *bytes = nullptr;
  *size = 0;
  return Call(engine, [&]() -> std::string {
    auto status =
        templatex::CompileTemplateToBinaryCached(json, directory ? directory : "", &engine->binary);
    if (!status.ok()) {
      templatex_rapidjson::StringBuffer buffer;
      templatex_rapidjson::Writer<templatex_rapidjson::StringBuffer> writer(buffer);
      writer.StartObject();
      writer.Key("error");
      writer.String(status.message().data(), status.message().size());
      writer.EndObject();
      return {buffer.GetString(), buffer.GetSize()};
    }
    *bytes = engine->binary.data();
    *size = engine->binary.size();
    return "{}";
  });
}

const char* TemplateXRegisterComponent(TemplateXEngine* engine, const char* manifest_json) {
  if (!engine || !manifest_json) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.RegisterComponent(manifest_json); });
}

const char* TemplateXDispatch(TemplateXEngine* engine, const char* id) {
  if (!engine || !id) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.Dispatch(id); });
}

const char* TemplateXRender(TemplateXEngine* engine, float width) {
  if (!engine) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.Render(width); });
}

const char* TemplateXRenderWithTextMeasurer(TemplateXEngine* engine, float width,
                                            TemplateXTextMeasurer measure, void* context) {
  if (!engine || !measure) {
    return "{\"error\":\"null engine or text measurer\"}";
  }
  return Call(engine, [&] { return engine->assembler.Render(width, measure, context); });
}

const char* TemplateXRenderWithTypedTextMeasurer(TemplateXEngine* engine, float width,
                                                 TXTypedTextMeasurer measure, void* context) {
  if (!engine || !measure) {
    return "{\"error\":\"null engine or text measurer\"}";
  }
  return Call(engine, [&] { return engine->assembler.RenderTyped(width, measure, context); });
}

const char* TemplateXUpdateData(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.UpdateData(json); });
}

const char* TemplateXUpdateTheme(TemplateXEngine* engine, const char* json) {
  if (!engine || !json) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.UpdateTheme(json); });
}

const char* TemplateXSetListWindow(TemplateXEngine* engine, const char* list_id, size_t first,
                                   size_t count) {
  if (!engine || !list_id) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.SetListWindow(list_id, first, count); });
}

const char* TemplateXDispatchEvent(TemplateXEngine* engine, const char* handle, const char* json) {
  if (!engine || !handle || !json) {
    return "{\"error\":\"null argument\"}";
  }
  return Call(engine, [&] { return engine->assembler.Dispatch(handle, json); });
}
