#ifndef TEMPLATEX_CORE_SHELL_UI_OPERATION_QUEUE_H_
#define TEMPLATEX_CORE_SHELL_UI_OPERATION_QUEUE_H_

#include <atomic>
#include <cassert>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <string>

#include "core/base/threading/task_runner.h"
#include "core/renderer/render_batch.h"
#include "core/renderer/ui_wrapper/painting/painting_context.h"

namespace templatex {
struct RenderCommit {
  uint64_t request_id;
  std::string snapshot;
  std::string operation_error;
  RenderBatch batch;
};

// Typed operations accumulate in execution order, including intermediate
// create/delete and layout operations. Optional diagnostic snapshots coalesce,
// but are never compared to generate render operations.
class UIOperationQueue final {
  struct State {
    bool closed = false;
    bool scheduled = false;
    uint64_t committed = 0;
    std::unique_ptr<RenderCommit> pending;
    std::function<void(RenderCommit)> apply;
    std::shared_ptr<PaintingContext> painting;
    std::function<void(uint64_t, const std::string&)> failed;
  };

 public:
  UIOperationQueue(std::shared_ptr<TaskRunner> ui, std::function<void(RenderCommit)> apply,
                   std::function<void(Task)> schedule_frame = {},
                   std::shared_ptr<Renderer> renderer = {},
                   std::function<void(uint64_t, const std::string&)> failed = {})
      : ui_(std::move(ui)),
        state_(std::make_shared<State>()),
        schedule_frame_(std::move(schedule_frame)) {
    state_->apply = std::move(apply);
    state_->failed = std::move(failed);
    if (renderer) {
      state_->painting = std::make_shared<PaintingContext>(std::move(renderer));
    }
  }

  ~UIOperationQueue() { Close(); }

  void Submit(RenderCommit commit, bool immediate = false) {
    assert(ui_->RunsTasksOnCurrentThread());
    if (state_->closed || commit.request_id <= state_->committed ||
        (state_->pending && commit.request_id <= state_->pending->request_id)) {
      return;
    }
    if (state_->pending) {
      auto& pending = *state_->pending;
      pending.batch.mutations.insert(pending.batch.mutations.end(),
                                     std::make_move_iterator(commit.batch.mutations.begin()),
                                     std::make_move_iterator(commit.batch.mutations.end()));
      pending.request_id = commit.request_id;
      pending.snapshot = std::move(commit.snapshot);
      pending.operation_error = std::move(commit.operation_error);
    } else {
      state_->pending = std::make_unique<RenderCommit>(std::move(commit));
    }
    if (state_->scheduled) {
      return;
    }
    state_->scheduled = true;
    auto flush = [state = state_] {
      state->scheduled = false;
      if (state->closed || !state->pending) {
        return;
      }
      auto commit = std::move(state->pending);
      auto painting = state->painting;
      if (painting) {
        auto status = painting->Apply(commit->batch);
        if (!status.ok()) {
          state->closed = true;
          state->pending.reset();
          auto failed = state->failed;
          state->apply = {};
          state->failed = {};
          state->painting.reset();
          if (failed) {
            failed(commit->request_id, status.message());
          }
          return;
        }
      }
      state->committed = commit->request_id;
      if (state->closed) {
        return;
      }
      // Closing from inside the callback clears state->apply. Keep its captures
      // alive until the invocation returns, even if the queue itself is deleted.
      auto apply = state->apply;
      if (apply) {
        apply(std::move(*commit));
      }
    };
    // A completed initial layout can mount on the next UI task. Waiting for
    // another vsync adds latency without coalescing an already visible tree.
    // Later commits retain frame batching; initial commits still coalesce FIFO
    // until this task runs, and Close cancels it through shared state.
    if (immediate) {
      flush();
    } else if (schedule_frame_ && state_->committed != 0) {
      schedule_frame_(std::move(flush));
    } else {
      ui_->Post(std::move(flush));
    }
  }

  void Close() {
    assert(ui_->RunsTasksOnCurrentThread());
    state_->closed = true;
    state_->pending.reset();
    state_->apply = {};
    if (state_->painting) {
      state_->painting->Close();
    }
    state_->painting.reset();
    state_->failed = {};
  }

 private:
  std::shared_ptr<TaskRunner> ui_;
  std::shared_ptr<State> state_;
  std::function<void(Task)> schedule_frame_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_SHELL_UI_OPERATION_QUEUE_H_
