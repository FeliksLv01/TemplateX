#ifndef TEMPLATEX_CORE_BASE_THREADING_TASK_RUNNER_H_
#define TEMPLATEX_CORE_BASE_THREADING_TASK_RUNNER_H_

#include <functional>
#include <memory>

namespace templatex {
using Task = std::function<void()>;

// Host adapters implement this against a serial execution queue. Post is FIFO,
// never inline, and thread-safe. Tasks must not throw across the loop boundary.
class TaskRunner {
 public:
  virtual ~TaskRunner() = default;
  virtual bool Post(Task task) = 0;
  virtual bool RunsTasksOnCurrentThread() const = 0;
};

std::shared_ptr<TaskRunner> CreateWorkerTaskRunner();

enum class ThreadStrategy { kAllOnUI, kMostOnEngine, kPartOnLayout, kMultiThreads };

// Hosts may inject the same runner into multiple roles and multiple Shells.
// Each host queue must accept posts until all instance teardown tasks drain.
struct TaskRunners {
  std::shared_ptr<TaskRunner> ui;
  std::shared_ptr<TaskRunner> engine;
  std::shared_ptr<TaskRunner> layout;
  static TaskRunners Create(ThreadStrategy strategy, std::shared_ptr<TaskRunner> ui);

  bool valid() const { return ui && engine && layout; }
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_THREADING_TASK_RUNNER_H_
