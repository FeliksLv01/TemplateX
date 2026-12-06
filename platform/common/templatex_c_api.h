#ifndef TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_C_API_H_
#define TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_C_API_H_

#include <stddef.h>

#include "core/layout/text_measure.h"
#include "platform/common/templatex_export.h"
#include "platform/common/templatex_logging.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TemplateXEngine TemplateXEngine;
typedef struct TemplateXA2UIProcessor TemplateXA2UIProcessor;

TEMPLATEX_API const char* TemplateXGetVersion(void);
// Creation returns NULL for a caught C++ failure. Fatal errors in dependencies
// are not recoverable. An internal C API failure requires destroying the handle.
TEMPLATEX_API TemplateXEngine* TemplateXEngineCreate(void);
// Destroy(NULL) is allowed. Destroy during an active call is ignored: the host
// must call again after the outer call returns. No deferred destruction occurs.
TEMPLATEX_API void TemplateXEngineDestroy(TemplateXEngine* engine);

// Returned UTF-8 is owned by engine, valid until its next call. Copy before reuse.
// Calls on a single engine must be serialized. Errors are {"error":"..."}.
// Reentry on the same handle (including from a logger/measurer) returns an error
// without modifying the outer operation. This is not cross-thread synchronization.
TEMPLATEX_API const char* TemplateXLoad(TemplateXEngine* engine, const char* json);
TEMPLATEX_API const char* TemplateXLoadBinary(TemplateXEngine* engine, const void* bytes,
                                              size_t size, const char* data_json);
// On success the binary buffer is borrowed until the next compilation or engine destruction.
TEMPLATEX_API const char* TemplateXCompileTemplateToBinary(TemplateXEngine* engine,
                                                           const char* json, const void** bytes,
                                                           size_t* size);
TEMPLATEX_API const char* TemplateXCompileTemplateToBinaryCached(TemplateXEngine* engine,
                                                                 const char* json,
                                                                 const char* directory,
                                                                 const void** bytes, size_t* size);
TEMPLATEX_API int TemplateXValidateBinary(const void* bytes, size_t size);
TEMPLATEX_API const char* TemplateXRegisterComponent(TemplateXEngine* engine,
                                                     const char* manifest_json);
TEMPLATEX_API const char* TemplateXDispatch(TemplateXEngine* engine, const char* id);
TEMPLATEX_API const char* TemplateXDispatchEvent(TemplateXEngine* engine, const char* handle,
                                                 const char* payload_json);
TEMPLATEX_API const char* TemplateXUpdateData(TemplateXEngine* engine, const char* patch_json);
TEMPLATEX_API const char* TemplateXUpdateTheme(TemplateXEngine* engine, const char* snapshot_json);
TEMPLATEX_API const char* TemplateXSetListWindow(TemplateXEngine* engine, const char* list_id,
                                                 size_t first, size_t count);
TEMPLATEX_API const char* TemplateXRender(TemplateXEngine* engine, float width);
// Callback is synchronous and retained only for this call. No engine re-entry.
// Must not throw. A defensive C++ exception guard reports measurement failure;
// native signals, Swift traps and Objective-C/Java exceptions are not caught here.
// Modes: 0 undefined, 1 exactly, 2 at most. NaN output reports measurement failure.
typedef void (*TemplateXTextMeasurer)(void*, const char*, float, int, float, int, float*, float*);
TEMPLATEX_API const char* TemplateXRenderWithTextMeasurer(TemplateXEngine* engine, float width,
                                                          TemplateXTextMeasurer measure,
                                                          void* context);

TEMPLATEX_API const char* TemplateXRenderWithTypedTextMeasurer(TemplateXEngine* engine, float width,
                                                               TXTypedTextMeasurer measure,
                                                               void* context);

// Complete A2UI messages only. Returned UTF-8 is owned by processor until its next call.
// The same serialization, reentry and active-call destruction rules apply here.
TEMPLATEX_API TemplateXA2UIProcessor* TemplateXA2UICreate(void);
TEMPLATEX_API void TemplateXA2UIDestroy(TemplateXA2UIProcessor* processor);
TEMPLATEX_API const char* TemplateXA2UIApply(TemplateXA2UIProcessor* processor,
                                             const char* message);
TEMPLATEX_API const char* TemplateXA2UIEvent(TemplateXA2UIProcessor* processor,
                                             const char* component_id);

#ifdef __cplusplus
}
#endif

#endif  // TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_C_API_H_
