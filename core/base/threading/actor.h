#pragma once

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
  };
 public:
  Actor(std::shared_ptr<TaskRunner> runner, std::function<std::unique_ptr<T>()> factory)
      : runner_(std::move(runner)), state_(std::make_shared<State>()) {
    bool accepted = runner_->Post([state = state_, factory = std::move(factory)] {
      state->impl = factory();
      if (state->closed.load()) state->impl.reset();
    });
    assert(accepted);
    (void)accepted;
  }
  ~Actor() { Close(); }
  Actor(const Actor&) = delete;
  Actor& operator=(const Actor&) = delete;
  bool Act(std::function<void(T&)> operation) {
    if (state_->closed.load()) return false;
    // Always enqueue even on the same loop: accepted event/data order is FIFO,
    // and callbacks cannot synchronously re-enter a partially applied update.
    return runner_->Post([state = state_, operation = std::move(operation)] {
      if (!state->closed.load() && state->impl) operation(*state->impl);
    });
  }
  void Close() {
    if (state_->closed.exchange(true)) return;
    bool accepted = runner_->Post([state = state_] { state->impl.reset(); });
    // Host loop must remain alive until queued actor destruction has drained.
    assert(accepted);
    (void)accepted;
  }
 private:
  std::shared_ptr<TaskRunner> runner_;
  std::shared_ptr<State> state_;
};
}
