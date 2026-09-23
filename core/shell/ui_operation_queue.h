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

// Coalescing never removes engine-side actions; visual diffs are calculated
// against the last *delivered* snapshot, after obsolete frames are dropped.
std::string DiffSnapshot(const std::string& previous, const std::string& current);
class UIOperationQueue final {
  struct State {
    bool closed = false, scheduled = false;
    uint64_t committed = 0;
    std::unique_ptr<RenderCommit> pending;
    std::string delivered_snapshot;
    std::function<void(RenderCommit)> apply;
  };
 public:
  UIOperationQueue(std::shared_ptr<TaskRunner> ui, std::function<void(RenderCommit)> apply,
                   std::function<void(Task)> schedule_frame = {})
      : ui_(std::move(ui)), state_(std::make_shared<State>()), schedule_frame_(std::move(schedule_frame)) { state_->apply = std::move(apply); }
  ~UIOperationQueue() { Close(); }
  void Submit(RenderCommit commit) {
    assert(ui_->RunsTasksOnCurrentThread());
    if (state_->closed || commit.request_id <= state_->committed ||
        (state_->pending && commit.request_id <= state_->pending->request_id)) return;
    state_->pending = std::make_unique<RenderCommit>(std::move(commit));
    if (state_->scheduled) return;
    state_->scheduled = true;
    auto flush = [state = state_] {
      state->scheduled = false;
      if (state->closed || !state->pending) return;
      auto commit = std::move(state->pending);
      state->committed = commit->request_id;
      auto complete = std::move(commit->snapshot);
      commit->snapshot = DiffSnapshot(state->delivered_snapshot, complete);
      state->delivered_snapshot = std::move(complete);
      state->apply(std::move(*commit));
    };
    if (schedule_frame_) schedule_frame_(std::move(flush)); else ui_->Post(std::move(flush));
  }
  void Close() {
    assert(ui_->RunsTasksOnCurrentThread());
    state_->closed = true; state_->pending.reset(); state_->apply = {};
  }
 private:
  std::shared_ptr<TaskRunner> ui_;
  std::shared_ptr<State> state_;
  std::function<void(Task)> schedule_frame_;
};
}
