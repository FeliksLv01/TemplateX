#include "core/shell/shell.h"

#include <atomic>
#include <cassert>
#include <cmath>
#include "core/base/threading/actor.h"
#include "core/document/document.h"

namespace templatex {
namespace {
struct EngineActor {
  TemplateDocument document;
  float width = 390;
};
struct LayoutActor {
  std::unique_ptr<TemplateDocument::RenderCache> cache = std::make_unique<TemplateDocument::RenderCache>(true);
  TextMeasureCallback measure;
  void* context;
  std::function<void()> release;
  LayoutActor(TextMeasureCallback m, void* c, std::function<void()> r)
      : measure(m), context(c), release(std::move(r)) {}
  ~LayoutActor() { cache.reset(); if (release) release(); }
};
struct NativeFacade {
  UIOperationQueue queue;
  std::function<void(uint64_t, const std::string&)> operation_result;
  NativeFacade(std::shared_ptr<TaskRunner> ui, std::function<void(RenderCommit)> apply,
               std::function<void(uint64_t, const std::string&)> report, std::function<void(Task)> frame)
      : queue(std::move(ui), std::move(apply), std::move(frame)), operation_result(std::move(report)) {}
};
}
struct Shell::Impl {
  TaskRunners runners;
  std::shared_ptr<std::atomic_bool> alive = std::make_shared<std::atomic_bool>(true);
  std::shared_ptr<Actor<NativeFacade>> native;
  std::shared_ptr<Actor<LayoutActor>> layout;
  std::shared_ptr<Actor<EngineActor>> engine;
  uint64_t sequence = 0;
  bool emit_snapshots = true;

  void Submit(std::function<std::string(EngineActor&)> operation, bool render_after = true) {
    assert(runners.ui->RunsTasksOnCurrentThread());
    if (!alive->load()) return;
    auto seq = ++sequence;
    engine->Act([operation = std::move(operation), render_after, seq, layout = layout, native = native, alive = alive, emit_snapshots = emit_snapshots](EngineActor& actor) {
      if (!alive->load()) return;
      auto error = operation(actor);
      if (error == "{}") error.clear();
      native->Act([seq, error, alive](NativeFacade& facade) {
        if (alive->load() && facade.operation_result) facade.operation_result(seq, error);
      });
      if (!render_after) return;
      // Transfer ordered, owning node operations; never share Engine Elements.
      auto task = actor.document.PrepareRender(actor.width, emit_snapshots);
      layout->Act([task = std::move(task), error = std::move(error), seq, native, alive, emit_snapshots](LayoutActor& actor) {
        if (!alive->load()) return;
        auto snapshot = task(actor.measure, actor.context, *actor.cache);
        if (!emit_snapshots && snapshot == "{}") snapshot.clear();
        auto batch = actor.cache->TakeRenderBatch();
        if (!alive->load()) return;
        native->Act([commit = RenderCommit{seq, std::move(snapshot), std::move(error), std::move(batch)}, alive](NativeFacade& facade) mutable {
          if (alive->load()) facade.queue.Submit(std::move(commit));
        });
      });
    });
  }
};

Shell::Shell(TaskRunners runners, TextMeasureCallback measure, void* context,
             std::function<void()> release, std::function<void(RenderCommit)> apply,
             std::function<void(uint64_t, const std::string&)> operation_result,
             std::function<void(Task)> schedule_frame, bool emit_snapshots)
    : impl_(std::make_unique<Impl>()) {
  assert(runners.valid() && runners.ui->RunsTasksOnCurrentThread());
  impl_->runners = runners;
  impl_->emit_snapshots = emit_snapshots;
  auto alive = impl_->alive;
  impl_->native = std::make_shared<Actor<NativeFacade>>(runners.ui, [ui = runners.ui, apply = std::move(apply), report = std::move(operation_result), frame = std::move(schedule_frame), alive] {
    return std::make_unique<NativeFacade>(ui, [apply, alive](RenderCommit commit) {
      if (alive->load()) apply(std::move(commit));
    }, [report, alive](uint64_t seq, const std::string& error) {
      if (alive->load() && report) report(seq, error);
    }, frame);
  });
  // Actor construction/destruction also runs if Close wins the initialization
  // race, so measurement resource release is never skipped.
  impl_->layout = std::make_shared<Actor<LayoutActor>>(runners.layout, [measure, context, release = std::move(release)] {
    return std::make_unique<LayoutActor>(measure, context, release);
  });
  impl_->engine = std::make_shared<Actor<EngineActor>>(runners.engine, [] { return std::make_unique<EngineActor>(); });
}
Shell::~Shell() { Close(); }
void Shell::Load(std::string json, float width) {
  impl_->Submit([json = std::move(json), width](EngineActor& actor) {
    if (!std::isfinite(width) || width < 160 || width > 4096) return std::string("{\"error\":\"invalid width\"}");
    auto result = actor.document.Load(json); if (result == "{}") actor.width = width; return result;
  });
}
void Shell::RegisterComponent(std::string manifest) {
  impl_->Submit([manifest = std::move(manifest)](EngineActor& actor) { return actor.document.RegisterComponent(manifest); }, false);
}
void Shell::UpdateData(std::string patch) {
  impl_->Submit([patch = std::move(patch)](EngineActor& actor) { return actor.document.UpdateData(patch); });
}
void Shell::Dispatch(std::string handle, std::string payload) {
  impl_->Submit([handle = std::move(handle), payload = std::move(payload)](EngineActor& actor) { return actor.document.Dispatch(handle, payload); });
}
void Shell::Resize(float width) {
  impl_->Submit([width](EngineActor& actor) {
    if (!std::isfinite(width) || width < 160 || width > 4096) return std::string("{\"error\":\"invalid width\"}");
    actor.width = width; return std::string("{}");
  });
}
void Shell::Close() {
  assert(impl_->runners.ui->RunsTasksOnCurrentThread());
  if (!impl_->alive->exchange(false)) return;
  impl_->engine->Close(); impl_->layout->Close(); impl_->native->Close();
}
}
