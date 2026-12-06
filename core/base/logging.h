#ifndef TEMPLATEX_CORE_BASE_LOGGING_H_
#define TEMPLATEX_CORE_BASE_LOGGING_H_

#include <functional>
#include <string_view>

namespace templatex {

enum class LogLevel { kWarning, kError };
using LogFunction = std::function<void(LogLevel, std::string_view)>;

// Process-wide host callback, normally installed before creating runtimes.
// Empty disables logging. Replacement does not wait for in-flight calls; their
// captured callback stays alive until they finish. Capture owned host resources.
// Called synchronously on the emitting thread, possibly concurrently. Hosts must
// return promptly, must not throw, and must copy the message before retaining it.
void SetLogFunction(LogFunction callback);
// A misbehaving callback's C++ exception is discarded; logging must not fail
// an otherwise valid operation. This cannot recover native signals or aborts.
void Log(LogLevel level, std::string_view message) noexcept;

}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_LOGGING_H_
