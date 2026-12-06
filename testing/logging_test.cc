#include "core/base/logging.h"

#include <atomic>
#include <cassert>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "core/renderer/template_assembler.h"
#include "platform/common/templatex_logging.h"

int main() {
  using namespace templatex;
  Log(LogLevel::kWarning, "no callback");
  int warnings = 0;
  int errors = 0;
  SetLogFunction([&](LogLevel level, std::string_view message) {
    assert(!message.empty());
    if (level == LogLevel::kWarning) {
      ++warnings;
    } else {
      ++errors;
    }
    Log(LogLevel::kError, "recursive log is ignored");
  });
  Log(LogLevel::kWarning, "warning");
  TemplateAssembler instance;
  assert(instance.Load("{") != "{}");
  assert(warnings == 1 && errors == 1);

  std::atomic<int> count{0};
  SetLogFunction([&](LogLevel, std::string_view) { ++count; });
  std::vector<std::thread> workers;
  for (int i = 0; i < 4; ++i) {
    workers.emplace_back([] {
      for (int j = 0; j < 100; ++j) {
        Log(LogLevel::kError, "concurrent");
      }
    });
  }
  for (auto& worker : workers) {
    worker.join();
  }
  assert(count == 400);

  auto owned = std::make_shared<int>(1);
  std::weak_ptr<int> weak = owned;
  std::promise<void> entered;
  std::promise<void> release;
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

  int throwing_calls = 0;
  SetLogFunction([&](LogLevel, std::string_view) {
    ++throwing_calls;
    throw std::runtime_error("host failure");
  });
  Log(LogLevel::kError, "first");
  Log(LogLevel::kWarning, "second");
  assert(throwing_calls == 2);  // Exception must not leave recursion suppression set.
  assert(instance.Load("{") != "{}");
  assert(throwing_calls == 3);
  SetLogFunction({});

  struct Host {
    std::atomic<int>* calls;
    std::atomic<int>* releases;
    std::promise<void>* entered = nullptr;
    std::shared_future<void> gate;
  };

  std::atomic<int> calls{0};
  std::atomic<int> releases{0};
  auto sink = +[](void* context, int level, const char* bytes, size_t length) {
    auto& host = *static_cast<Host*>(context);
    assert(level == TemplateXLogWarning || level == TemplateXLogError);
    assert(bytes && length > 0);
    if (level == TemplateXLogWarning) {
      assert(std::string(bytes, length) == std::string("a\0b", 3));
    }
    ++*host.calls;
    if (host.entered) {
      host.entered->set_value();
      host.gate.wait();
    }
  };
  auto destroy = +[](void* context) {
    auto* host = static_cast<Host*>(context);
    ++*host->releases;
    delete host;
  };
  assert(TemplateXSetLogCallback(new Host{&calls, &releases}, sink, destroy) == 1);
  Log(LogLevel::kWarning, std::string_view("a\0b", 3));
  assert(instance.Load("{") != "{}");  // Actual producer -> C boundary.
  assert(calls == 2 && releases == 0);
  std::promise<void> c_entered;
  std::promise<void> c_release;
  assert(TemplateXSetLogCallback(
             new Host{&calls, &releases, &c_entered, c_release.get_future().share()}, sink,
             destroy) == 1);
  assert(releases == 1);
  std::thread c_in_flight([] { Log(LogLevel::kError, "in flight"); });
  c_entered.get_future().wait();
  assert(TemplateXSetLogCallback(nullptr, nullptr, nullptr) == 1);
  assert(releases == 1);  // Unregister does not free an executing host context.
  c_release.set_value();
  c_in_flight.join();
  assert(releases == 2 && calls == 3);
  Log(LogLevel::kError, "unregistered");
  assert(calls == 3);
  assert(TemplateXSetLogCallback(new Host{&calls, &releases}, nullptr, destroy) == 1);
  assert(releases == 3);  // Even a disable call consumes the supplied context.
}
