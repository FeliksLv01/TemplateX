#ifndef TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_LOGGING_H_
#define TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_LOGGING_H_

#include <stddef.h>

#include "platform/common/templatex_export.h"

#ifdef __cplusplus
extern "C" {
#endif

enum TemplateXLogLevel { TemplateXLogWarning = 1, TemplateXLogError = 2 };

typedef void (*TemplateXLogCallback)(void* context, int level, const char* message, size_t length);
typedef void (*TemplateXLogRelease)(void* context);

// One process-wide host sink, shared with C++ SetLogFunction. NULL disables it.
// Returns 1 on success, 0 on registration failure (previous sink unchanged).
// Ownership of context transfers on every call, including failure/disable;
// release, when non-NULL, is called exactly once after its final in-flight use.
// Replacement does not wait for running calls. Both callbacks may execute on
// any emitting/releasing thread. They must be thread-safe, prompt and nonthrowing.
// UTF-8 bytes are borrowed only during the call, not necessarily NUL-terminated.
// No UI calls, default output or dispatch queue is provided by this API.
TEMPLATEX_API int TemplateXSetLogCallback(void* context, TemplateXLogCallback callback,
                                          TemplateXLogRelease release);

#ifdef __cplusplus
}
#endif
#endif
