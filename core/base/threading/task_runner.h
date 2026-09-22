#pragma once

#include <functional>
#include <memory>

namespace templatex {
using Task = std::function<void()>;

// Host UI adapters implement this against their native event loop. Post is FIFO,
// never inline, and thread-safe. Tasks must not throw across the loop boundary.
class TaskRunner {
 public:
  virtual ~TaskRunner() = default;
  virtual bool Post(Task task) = 0;
  virtual bool RunsTasksOnCurrentThread() const = 0;
};

std::shared_ptr<TaskRunner> CreateWorkerTaskRunner();

enum class ThreadStrategy { kAllOnUI, kMostOnEngine, kPartOnLayout, kMultiThreads };
struct TaskRunners {
  std::shared_ptr<TaskRunner> ui, engine, layout;
  static TaskRunners Create(ThreadStrategy strategy, std::shared_ptr<TaskRunner> ui);
  bool valid() const { return ui && engine && layout; }
};
}
