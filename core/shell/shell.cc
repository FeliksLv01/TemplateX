#include "core/shell/shell.h"

#include <atomic>
#include <cassert>
#include <cmath>

#include "core/base/threading/actor.h"
#include "core/renderer/template_assembler.h"

namespace templatex {
namespace {
struct EngineActor {
  TemplateAssembler assembler;
  float width = 390;
  bool loaded = false;
};
struct LayoutActor {
  std::unique_ptr<TemplateAssembler::RenderCache> cache =
      std::make_unique<TemplateAssembler::RenderCache>(true);
  TextMeasureCallback measure;
  void* context;
  std::function<void()> release;
  LayoutActor(TextMeasureCallback m, void* c, std::function<void()> r)
      : measure(m), context(c), release(std::move(r)) {}
  ~LayoutActor() {
    cache.reset();
    if (release) release();
  }
};
struct NativeFacade {
  UIOperationQueue queue;
  std::function<void(uint64_t, const std::string&)> operation_result;
  NativeFacade(std::shared_ptr<TaskRunner> ui, std::function<void(RenderCommit)> apply,
               std::function<void(uint64_t, const std::string&)> report,
               std::function<void(Task)> frame, std::shared_ptr<Renderer> renderer,
               std::shared_ptr<std::atomic_bool> alive)
      : queue(std::move(ui), std::move(apply), std::move(frame), std::move(renderer),
              [report, alive](uint64_t id, const std::string& error) {
                if (report) report(id, error);
                alive->store(false);
              }),
        operation_result(std::move(report)) {}
};
}  // namespace
struct Shell::Impl {
  TaskRunners runners;
  std::shared_ptr<std::atomic_bool> alive = std::make_shared<std::atomic_bool>(true);
  std::shared_ptr<Actor<NativeFacade>> native;
  std::shared_ptr<Actor<LayoutActor>> layout;
  std::shared_ptr<Actor<EngineActor>> engine;
  uint64_t sequence = 0;
  TXTypedTextMeasurer typed_measure = nullptr;
  bool emit_snapshots = false;

  void Submit(std::function<std::string(EngineActor&)> operation, bool render_after = true) {
    assert(runners.ui->RunsTasksOnCurrentThread());
    if (!alive->load()) return;
    auto seq = ++sequence;
    engine->Act([operation = std::move(operation), render_after, seq, layout = layout,
                 native = native, alive = alive, typed_measure = typed_measure,
                 emit_snapshots = emit_snapshots](EngineActor& actor) {
      if (!alive->load()) return;
      auto error = operation(actor);
      if (error == "{}") error.clear();
      native->Act([seq, error, alive](NativeFacade& facade) {
        if (alive->load() && facade.operation_result) facade.operation_result(seq, error);
      });
      if (!render_after || !actor.loaded) return;
      // Transfer ordered, owning node operations; never share Engine Elements.
      auto task = actor.assembler.PrepareRender(actor.width, emit_snapshots, typed_measure);
      layout->Act([task = std::move(task), error = std::move(error), seq, native, alive,
                   emit_snapshots](LayoutActor& actor) {
        if (!alive->load()) return;
        auto snapshot = task(actor.measure, actor.context, *actor.cache);
        if (snapshot.starts_with("{\"error\":")) {
          // Layout errors are operation results, not coalescible visual state.
          native->Act([seq, error = std::move(snapshot), alive](NativeFacade& facade) {
            if (alive->load() && facade.operation_result) facade.operation_result(seq, error);
          });
          return;
        }
        if (!emit_snapshots && snapshot == "{}") snapshot.clear();
        auto batch = actor.cache->TakeRenderBatch();
        if (!alive->load()) return;
        native->Act(
            [commit = RenderCommit{seq, std::move(snapshot), std::move(error), std::move(batch)},
             alive](NativeFacade& facade) mutable {
              if (alive->load()) facade.queue.Submit(std::move(commit));
            });
      });
    });
  }
};

Shell::Shell(TaskRunners runners, TextMeasureCallback measure, void* context,
             std::function<void()> release, std::function<void(RenderCommit)> apply,
             std::function<void(uint64_t, const std::string&)> operation_result,
             std::function<void(Task)> schedule_frame, bool emit_snapshots,
             std::shared_ptr<Renderer> renderer)
    : Shell(std::move(runners), measure, context, std::move(release), std::move(apply),
            std::move(operation_result), std::move(schedule_frame), emit_snapshots,
            std::move(renderer), nullptr) {}
Shell::Shell(TaskRunners runners, TextMeasureCallback measure, void* context,
             std::function<void()> release, std::function<void(RenderCommit)> apply,
             std::function<void(uint64_t, const std::string&)> operation_result,
             std::function<void(Task)> schedule_frame, bool emit_snapshots,
             std::shared_ptr<Renderer> renderer, TXTypedTextMeasurer typed)
    : impl_(std::make_unique<Impl>()) {
  assert(runners.valid() && runners.ui->RunsTasksOnCurrentThread());
  impl_->typed_measure = typed;
  impl_->runners = runners;
  impl_->emit_snapshots = emit_snapshots;
  auto alive = impl_->alive;
  impl_->native = std::make_shared<Actor<NativeFacade>>(
      runners.ui, [ui = runners.ui, apply = std::move(apply), report = std::move(operation_result),
                   frame = std::move(schedule_frame), alive, renderer = std::move(renderer)] {
        return std::make_unique<NativeFacade>(
            ui,
            [apply, alive](RenderCommit commit) {
              if (alive->load() && apply) apply(std::move(commit));
            },
            [report, alive](uint64_t seq, const std::string& error) {
              if (alive->load() && report) report(seq, error);
            },
            frame, renderer, alive);
      });
  auto failed = [native = impl_->native, alive] {
    native->Act([alive](NativeFacade& facade) {
      if (!alive->load()) return;
      facade.queue.Close();
      auto report = facade.operation_result;
      if (report) report(0, "internal asynchronous engine failure; close this instance");
      alive->store(false);
    });
  };
  // Actor construction/destruction also runs if Close wins the initialization
  // race, so measurement resource release is never skipped.
  impl_->layout = std::make_shared<Actor<LayoutActor>>(
      runners.layout,
      [measure, context, release = std::move(release)] {
        try {
          return std::make_unique<LayoutActor>(measure, context, release);
        } catch (...) {
          if (release) release();
          throw;
        }
      },
      failed);
  impl_->engine = std::make_shared<Actor<EngineActor>>(
      runners.engine, [] { return std::make_unique<EngineActor>(); }, failed);
}
Shell::~Shell() { Close(); }
void Shell::Load(std::string json, float width) { Load(std::move(json), width, 0); }
void Shell::Load(std::string json, float width, size_t initial_root_list_count) {
  impl_->Submit([json = std::move(json), width, initial_root_list_count](EngineActor& actor) {
    if (!std::isfinite(width) || width < 160 || width > 4096)
      return std::string("{\"error\":\"invalid width\"}");
    auto result = actor.assembler.Load(json, initial_root_list_count);
    if (result == "{}") {
      actor.width = width;
      actor.loaded = true;
    }
    return result;
  });
}
void Shell::RegisterComponent(std::string manifest) {
  impl_->Submit([manifest = std::move(manifest)](
                    EngineActor& actor) { return actor.assembler.RegisterComponent(manifest); },
                false);
}
void Shell::UpdateData(std::string patch) {
  impl_->Submit(
      [patch = std::move(patch)](EngineActor& actor) { return actor.assembler.UpdateData(patch); });
}
void Shell::ApplyListEdit(std::string edit) {
  impl_->Submit(
      [edit = std::move(edit)](EngineActor& actor) { return actor.assembler.ApplyListEdit(edit); });
}
void Shell::UpdateTheme(std::string snapshot) {
  impl_->Submit([snapshot = std::move(snapshot)](
                    EngineActor& actor) { return actor.assembler.UpdateTheme(snapshot); },
                true);
}
void Shell::SetListWindow(std::string list_id, size_t first, size_t count) {
  impl_->Submit([list_id = std::move(list_id), first, count](EngineActor& actor) {
    return actor.assembler.SetListWindow(list_id, first, count);
  });
}
void Shell::Dispatch(std::string handle, std::string payload) {
  impl_->Submit([handle = std::move(handle), payload = std::move(payload)](EngineActor& actor) {
    return actor.assembler.Dispatch(handle, payload);
  });
}
void Shell::Resize(float width) {
  impl_->Submit([width](EngineActor& actor) {
    if (!std::isfinite(width) || width < 160 || width > 4096)
      return std::string("{\"error\":\"invalid width\"}");
    actor.width = width;
    return std::string("{}");
  });
}
void Shell::Close() {
  assert(impl_->runners.ui->RunsTasksOnCurrentThread());
  impl_->alive->store(false);
  impl_->engine->Close();
  impl_->layout->Close();
  impl_->native->Close();
}
}  // namespace templatex
