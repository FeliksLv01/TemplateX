#include "core/layout/yoga/yoga_logging.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string_view>

#include "core/base/logging.h"

namespace templatex {
namespace {
int YogaLog(TemplateXYGConfigConstRef, TemplateXYGNodeConstRef, TemplateXYGLogLevel level,
            const char* format, va_list args) noexcept {
  if (level != TemplateXYGLogLevelWarn && level != TemplateXYGLogLevelError &&
      level != TemplateXYGLogLevelFatal) {
    return 0;
  }
  // Bounded stack formatting keeps diagnostics usable on allocation/error paths.
  char message[4096] = "[Yoga] ";
  constexpr size_t kPrefix = sizeof("[Yoga] ") - 1;
  va_list copy;
  va_copy(copy, args);
  const int required = std::vsnprintf(message + kPrefix, sizeof(message) - kPrefix, format, copy);
  va_end(copy);
  if (required < 0) {
    Log(LogLevel::kError, "[Yoga] log formatting failed");
    return required;
  }
  const size_t length = std::min(kPrefix + static_cast<size_t>(required), sizeof(message) - 1);
  if (static_cast<size_t>(required) >= sizeof(message) - kPrefix) {
    constexpr char kSuffix[] = "... [truncated]";
    std::memcpy(message + length - (sizeof(kSuffix) - 1), kSuffix, sizeof(kSuffix) - 1);
  }
  Log(level == TemplateXYGLogLevelWarn ? LogLevel::kWarning : LogLevel::kError,
      std::string_view(message, length));
  // Fatal is reported as error, but Yoga still performs its own fatal handling.
  return required;
}
}  // namespace

void ConfigureYogaLogging(TemplateXYGConfigRef config) {
  TemplateXYGConfigSetLogger(config, YogaLog);
}
}  // namespace templatex
