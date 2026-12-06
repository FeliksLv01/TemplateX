#include "core/base/threading/task_runner.h"

#ifndef __EMSCRIPTEN__
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace templatex {
namespace {
class WorkerTaskRunner final : public TaskRunner {
  struct Loop {
    std::mutex mutex;
    std::condition_variable wake;
    std::deque<Task> tasks;
    bool stopped = false;
  };

 public:
  WorkerTaskRunner()
      : loop_(std::make_shared<Loop>()), thread_([loop = loop_] {
          for (;;) {
            Task task;
            {
              std::unique_lock lock(loop->mutex);
              loop->wake.wait(lock, [&] { return loop->stopped || !loop->tasks.empty(); });
              if (loop->tasks.empty()) {
                return;
              }
              task = std::move(loop->tasks.front());
              loop->tasks.pop_front();
            }
            task();
          }
        }) {}

  ~WorkerTaskRunner() override {
    {
      std::lock_guard lock(loop_->mutex);
      loop_->stopped = true;
    }
    loop_->wake.notify_one();
    // The loop captures only its own state, never the destroyed runner object.
    if (thread_.get_id() == std::this_thread::get_id()) {
      thread_.detach();
    } else {
      thread_.join();
    }
  }

  bool Post(Task task) override {
    {
      std::lock_guard lock(loop_->mutex);
      if (loop_->stopped) {
        return false;
      }
      loop_->tasks.push_back(std::move(task));
    }
    loop_->wake.notify_one();
    return true;
  }

  bool RunsTasksOnCurrentThread() const override {
    return thread_.get_id() == std::this_thread::get_id();
  }

 private:
  std::shared_ptr<Loop> loop_;
  std::thread thread_;
};
}  // namespace

std::shared_ptr<TaskRunner> CreateWorkerTaskRunner() {
  return std::make_shared<WorkerTaskRunner>();
}
}  // namespace templatex
#else
namespace templatex {
// Browser DOM measurement stays on the host loop. No implicit pthread/JS worker.
std::shared_ptr<TaskRunner> CreateWorkerTaskRunner() { return nullptr; }
}  // namespace templatex
#endif

namespace templatex {
TaskRunners TaskRunners::Create(ThreadStrategy strategy, std::shared_ptr<TaskRunner> ui) {
  TaskRunners result{ui, ui, ui};
  if (!ui || !ui->RunsTasksOnCurrentThread()) {
    return {};
  }
  if (strategy == ThreadStrategy::kMostOnEngine || strategy == ThreadStrategy::kMultiThreads) {
    result.engine = CreateWorkerTaskRunner();
  }
  if (strategy == ThreadStrategy::kMostOnEngine) {
    result.layout = result.engine;
  }
  if (strategy == ThreadStrategy::kPartOnLayout || strategy == ThreadStrategy::kMultiThreads) {
    result.layout = CreateWorkerTaskRunner();
  }
  return result;
}
}  // namespace templatex
