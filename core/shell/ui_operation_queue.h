#pragma once

#include <atomic>
#include <cassert>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include "core/base/threading/task_runner.h"

namespace templatex {
struct RenderCommit {
  uint64_t request_id;
  std::string snapshot;
  std::string operation_error;
};

// UI-owned queue of complete snapshots, not individual property mutations.
// Coalescing never removes engine-side actions; only obsolete visual commits.
class UIOperationQueue final {
  struct State {
    bool closed = false, scheduled = false;
    uint64_t committed = 0;
    std::unique_ptr<RenderCommit> pending;
    std::function<void(RenderCommit)> apply;
  };
 public:
  UIOperationQueue(std::shared_ptr<TaskRunner> ui, std::function<void(RenderCommit)> apply)
      : ui_(std::move(ui)), state_(std::make_shared<State>()) { state_->apply = std::move(apply); }
  ~UIOperationQueue() { Close(); }
  void Submit(RenderCommit commit) {
    assert(ui_->RunsTasksOnCurrentThread());
    if (state_->closed || commit.request_id <= state_->committed ||
        (state_->pending && commit.request_id <= state_->pending->request_id)) return;
    state_->pending = std::make_unique<RenderCommit>(std::move(commit));
    if (state_->scheduled) return;
    state_->scheduled = true;
    ui_->Post([state = state_] {
      state->scheduled = false;
      if (state->closed || !state->pending) return;
      auto commit = std::move(state->pending);
      state->committed = commit->request_id;
      state->apply(std::move(*commit));
    });
  }
  void Close() {
    assert(ui_->RunsTasksOnCurrentThread());
    state_->closed = true; state_->pending.reset(); state_->apply = {};
  }
 private:
  std::shared_ptr<TaskRunner> ui_;
  std::shared_ptr<State> state_;
};
}
