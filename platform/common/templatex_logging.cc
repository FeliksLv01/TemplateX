#include "platform/common/templatex_logging.h"

#include <memory>
#include <utility>

#include "core/base/logging.h"

namespace {
struct LogContext {
  void* value;
  TemplateXLogCallback callback;
  TemplateXLogRelease release;

  LogContext(void* v, TemplateXLogCallback c, TemplateXLogRelease r)
      : value(v), callback(c), release(r) {}

  LogContext(const LogContext&) = delete;

  LogContext(LogContext&& other) noexcept
      : value(other.value),
        callback(other.callback),
        release(std::exchange(other.release, nullptr)) {}

  ~LogContext() {
    // Host release functions have the same nonthrowing contract as log sinks.
    try {
      if (release) {
        release(value);
      }
    } catch (...) {
    }
  }
};
}  // namespace

extern "C" int TemplateXSetLogCallback(void* context, TemplateXLogCallback callback,
                                       TemplateXLogRelease release) {
  LogContext owned(context, callback, release);
  try {
    if (!callback) {
      templatex::SetLogFunction({});
      return 1;
    }
    auto retained = std::make_shared<LogContext>(std::move(owned));
    templatex::SetLogFunction([retained](templatex::LogLevel level, std::string_view message) {
      retained->callback(
          retained->value,
          level == templatex::LogLevel::kWarning ? TemplateXLogWarning : TemplateXLogError,
          message.data(), message.size());
    });
    return 1;
  } catch (...) {
    return 0;
  }
}
