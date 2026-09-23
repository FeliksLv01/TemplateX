#include "core/base/logging.h"

#include <memory>
#include <mutex>
#include <utility>

namespace templatex {
namespace {
std::mutex callback_mutex;
std::shared_ptr<const LogFunction> log_function;
thread_local bool emitting = false;
}  // namespace

void SetLogFunction(LogFunction callback) {
  auto next = callback ? std::make_shared<const LogFunction>(std::move(callback)) : nullptr;
  {
    std::lock_guard lock(callback_mutex);
    log_function.swap(next);
  }
  // A host capture may release platform resources or replace the callback.
  // Never destroy it under the registration lock.
}

void Log(LogLevel level, std::string_view message) {
  if (emitting) return;
  std::shared_ptr<const LogFunction> callback;
  {
    std::lock_guard lock(callback_mutex);
    callback = log_function;
  }
  if (!callback) return;
  emitting = true;
  (*callback)(level, message);
  emitting = false;
}

}  // namespace templatex
