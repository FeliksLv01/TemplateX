#include <cassert>
#include <cmath>
#include <string>
#include <vector>

#include "third_party/yoga/source/templatex_yoga_prefix.h"
#include <yoga/debug/Log.h>

// The public Yoga wrapper clears the namespace prefix used by Log.h above.
#include "core/base/logging.h"
#include "core/layout/yoga/yoga_logging.h"

int main() {
  namespace yoga = facebook::templatex_yoga;
  auto config = TemplateXYGConfigNew();
  templatex::ConfigureYogaLogging(config);
  std::vector<std::pair<templatex::LogLevel, std::string>> messages;
  templatex::SetLogFunction(
      [&](auto level, auto message) { messages.emplace_back(level, message); });
  auto* internal = reinterpret_cast<const yoga::Config*>(config);
  yoga::log(internal, yoga::LogLevel::Warn, "%s %d", "warning", 42);
  yoga::log(internal, yoga::LogLevel::Error, "%s", "错误🙂");
  yoga::log(internal, yoga::LogLevel::Info, "ignored");
  yoga::log(internal, yoga::LogLevel::Debug, "ignored");
  yoga::log(internal, yoga::LogLevel::Verbose, "ignored");
  assert(messages.size() == 2);
  assert(messages[0].first == templatex::LogLevel::kWarning &&
         messages[0].second == "[Yoga] warning 42");
  assert(messages[1].first == templatex::LogLevel::kError && messages[1].second == "[Yoga] 错误🙂");
  yoga::log(internal, yoga::LogLevel::Error, "a%cb", 0);
  assert(messages.back().second == std::string("[Yoga] a\0b", 10));
  yoga::log(internal, yoga::LogLevel::Warn, "%s", std::string(10000, 'x').c_str());
  assert(messages.back().second.size() == 4095 &&
         messages.back().second.ends_with("... [truncated]"));
  // Logging severity alone does not abort. Do not invoke a fatal assertion here.
  yoga::log(internal, yoga::LogLevel::Fatal, "fatal diagnostic");
  assert(messages.back().first == templatex::LogLevel::kError);
  auto node = TemplateXYGNodeNewWithConfig(config);
  TemplateXYGNodeSetMeasureFunc(node,
                                [](TemplateXYGNodeConstRef, float, TemplateXYGMeasureMode, float,
                                   TemplateXYGMeasureMode) -> TemplateXYGSize { return {-1, -1}; });
  TemplateXYGNodeCalculateLayout(node, NAN, NAN, TemplateXYGDirectionLTR);
  assert(messages.back().first == templatex::LogLevel::kWarning);
  assert(messages.back().second.find("Measure function returned an invalid dimension") !=
         std::string::npos);
  TemplateXYGNodeFree(node);
  const auto count = messages.size();
  templatex::SetLogFunction({});
  yoga::log(internal, yoga::LogLevel::Warn, "disabled");
  assert(messages.size() == count);
  TemplateXYGConfigFree(config);
}
