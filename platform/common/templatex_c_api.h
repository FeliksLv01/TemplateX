#ifndef TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_C_API_H_
#define TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_C_API_H_

#include "platform/common/templatex_export.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TemplateXEngine TemplateXEngine;

TEMPLATEX_API const char* TemplateXGetVersion(void);
TEMPLATEX_API TemplateXEngine* TemplateXEngineCreate(void);
TEMPLATEX_API void TemplateXEngineDestroy(TemplateXEngine* engine);

// Returned UTF-8 is owned by engine, valid until its next call. Copy before reuse.
// Calls on a single engine must be serialized. Errors are {"error":"..."}.
TEMPLATEX_API const char* TemplateXLoad(TemplateXEngine* engine, const char* json);
TEMPLATEX_API const char* TemplateXDispatch(TemplateXEngine* engine, const char* id);
TEMPLATEX_API const char* TemplateXDispatchEvent(TemplateXEngine* engine, const char* handle, const char* payload_json);
TEMPLATEX_API const char* TemplateXUpdateData(TemplateXEngine* engine, const char* patch_json);
TEMPLATEX_API const char* TemplateXRender(TemplateXEngine* engine, float width);
// Callback is synchronous and retained only for this call. No engine re-entry.
// Modes: 0 undefined, 1 exactly, 2 at most. NaN output reports measurement failure.
typedef void (*TemplateXTextMeasurer)(void*, const char*, float, int, float, int, float*, float*);
TEMPLATEX_API const char* TemplateXRenderWithTextMeasurer(TemplateXEngine* engine, float width,
                                                       TemplateXTextMeasurer measure, void* context);

#ifdef __cplusplus
}
#endif

#endif  // TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_C_API_H_
