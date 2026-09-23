#include "core/base/logging.h"
#include "core/document/document.h"

#include <atomic>
#include <cassert>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <vector>

int main() {
  using namespace templatex;
  Log(LogLevel::kWarning, "no callback");
  int warnings = 0;
  int errors = 0;
  SetLogFunction([&](LogLevel level, std::string_view message) {
    assert(!message.empty());
    if (level == LogLevel::kWarning) ++warnings;
    else ++errors;
    Log(LogLevel::kError, "recursive log is ignored");
  });
  Log(LogLevel::kWarning, "warning");
  TemplateDocument document;
  assert(document.Load("{") != "{}");
  assert(warnings == 1 && errors == 1);

  std::atomic<int> count{0};
  SetLogFunction([&](LogLevel, std::string_view) { ++count; });
  std::vector<std::thread> workers;
  for (int i = 0; i < 4; ++i) workers.emplace_back([] {
    for (int j = 0; j < 100; ++j) Log(LogLevel::kError, "concurrent");
  });
  for (auto& worker : workers) worker.join();
  assert(count == 400);

  auto owned = std::make_shared<int>(1);
  std::weak_ptr<int> weak = owned;
  std::promise<void> entered, release;
  auto released = release.get_future().share();
  SetLogFunction([owned, &entered, released](LogLevel, std::string_view) {
    entered.set_value();
    released.wait();
  });
  owned.reset();
  std::thread in_flight([] { Log(LogLevel::kError, "in flight"); });
  entered.get_future().wait();
  SetLogFunction({});
  assert(!weak.expired());
  release.set_value();
  in_flight.join();
  assert(weak.expired());
  Log(LogLevel::kError, "disabled");
}
