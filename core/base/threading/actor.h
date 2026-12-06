#ifndef TEMPLATEX_CORE_BASE_THREADING_ACTOR_H_
#define TEMPLATEX_CORE_BASE_THREADING_ACTOR_H_

#include <atomic>
#include <cassert>
#include <memory>

#include "core/base/threading/task_runner.h"

namespace templatex {
// Actor state is shared only as a mailbox/lifetime token. The implementation is
// uniquely owned, created, accessed and destroyed on its assigned runner.
template <class T>
class Actor final {
  struct State {
    std::atomic_bool closed{false};
    std::unique_ptr<T> impl;
    std::function<void()> failed;
  };

 public:
  Actor(std::shared_ptr<TaskRunner> runner, std::function<std::unique_ptr<T>()> factory,
        std::function<void()> failed = {})
      : runner_(std::move(runner)), state_(std::make_shared<State>()) {
    state_->failed = std::move(failed);
    bool accepted = runner_->Post([state = state_, factory = std::move(factory)] {
      try {
        state->impl = factory();
      } catch (...) {
        if (!state->failed) {
          throw;
        }
        state->closed.store(true);
        state->failed();
        return;
      }
      if (state->closed.load()) {
        state->impl.reset();
      }
    });
    assert(accepted);
    (void)accepted;
  }

  // A host facade already constructed on its owning loop is ready immediately.
  Actor(std::shared_ptr<TaskRunner> runner, std::unique_ptr<T> ready)
      : runner_(std::move(runner)), state_(std::make_shared<State>()) {
    assert(runner_->RunsTasksOnCurrentThread());
    state_->impl = std::move(ready);
  }

  void ActNow(std::function<void(T&)> operation) {
    assert(runner_->RunsTasksOnCurrentThread());
    if (!state_->closed.load() && state_->impl) {
      operation(*state_->impl);
    }
  }

  ~Actor() { Close(); }

  Actor(const Actor&) = delete;
  Actor& operator=(const Actor&) = delete;

  bool Act(std::function<void(T&)> operation) {
    if (state_->closed.load()) {
      return false;
    }
    // Always enqueue even on the same loop: accepted event/data order is FIFO,
    // and callbacks cannot synchronously re-enter a partially applied update.
    return runner_->Post([state = state_, operation = std::move(operation)] {
      if (!state->closed.load() && state->impl) {
        try {
          operation(*state->impl);
        } catch (...) {
          if (!state->failed) {
            throw;
          }
          state->closed.store(true);
          state->impl.reset();
          state->failed();
        }
      }
    });
  }

  void Close() {
    if (state_->closed.exchange(true)) {
      return;
    }
    bool accepted = runner_->Post([state = state_] { state->impl.reset(); });
    // Host loop must remain alive until queued actor destruction has drained.
    assert(accepted);
    (void)accepted;
  }

 private:
  std::shared_ptr<TaskRunner> runner_;
  std::shared_ptr<State> state_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_THREADING_ACTOR_H_
