#include "core/shell/shell.h"

#include <atomic>
#include <cassert>
#include <cmath>

#include "core/base/threading/actor.h"
#include "core/renderer/template_assembler.h"
#include "core/shell/prefetch_cache.h"

namespace templatex {
namespace {
struct EngineActor {
  std::unique_ptr<TemplateAssembler> assembler = std::make_unique<TemplateAssembler>();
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
    if (release) {
      release();
    }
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
                if (report) {
                  report(id, error);
                }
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

  std::function<void(const std::string&)> actions;
  bool prefetch_eligible = true;
  std::string theme;
  bool legacy_measure = false;

  void Submit(std::function<std::string(EngineActor&)> operation, bool render_after = true) {
    assert(runners.ui->RunsTasksOnCurrentThread());
    if (!alive->load()) {
      return;
    }
    prefetch_eligible = false;
    auto seq = ++sequence;
    engine->Act([operation = std::move(operation), render_after, seq, layout = layout,
                 native = native, alive = alive, typed_measure = typed_measure,
                 emit_snapshots = emit_snapshots](EngineActor& actor) {
      if (!alive->load()) {
        return;
      }
      auto error = operation(actor);
      if (error == "{}") {
        error.clear();
      }
      native->Act([seq, error, alive](NativeFacade& facade) {
        if (alive->load() && facade.operation_result) {
          facade.operation_result(seq, error);
        }
      });
      if (!render_after || !actor.loaded) {
        return;
      }
      // Transfer ordered, owning node operations; never share Engine Elements.
      auto task = actor.assembler->PrepareRender(actor.width, emit_snapshots, typed_measure);
      layout->Act([task = std::move(task), error = std::move(error), seq, native, alive,
                   emit_snapshots](LayoutActor& actor) {
        if (!alive->load()) {
          return;
        }
        auto snapshot = task(actor.measure, actor.context, *actor.cache);
        if (snapshot.starts_with("{\"error\":")) {
          // Layout errors are operation results, not coalescible visual state.
          native->Act([seq, error = std::move(snapshot), alive](NativeFacade& facade) {
            if (alive->load() && facade.operation_result) {
              facade.operation_result(seq, error);
            }
          });
          return;
        }
        if (!emit_snapshots && snapshot == "{}") {
          snapshot.clear();
        }
        auto batch = actor.cache->TakeRenderBatch();
        if (!alive->load()) {
          return;
        }
        native->Act(
            [commit = RenderCommit{seq, std::move(snapshot), std::move(error), std::move(batch)},
             alive](NativeFacade& facade) mutable {
              if (alive->load()) {
                facade.queue.Submit(std::move(commit));
              }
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
             std::shared_ptr<Renderer> renderer, TXTypedTextMeasurer typed,
             std::function<void(const std::string&)> actions)
    : impl_(std::make_unique<Impl>()) {
  assert(runners.valid() && runners.ui->RunsTasksOnCurrentThread());
  impl_->legacy_measure = measure != nullptr;
  impl_->typed_measure = typed;
  impl_->actions = std::move(actions);
  impl_->runners = runners;
  impl_->emit_snapshots = emit_snapshots;
  auto alive = impl_->alive;
  impl_->native = std::make_shared<Actor<NativeFacade>>(
      runners.ui,
      std::make_unique<NativeFacade>(
          runners.ui,
          [apply, alive](RenderCommit commit) {
            if (alive->load() && apply) {
              apply(std::move(commit));
            }
          },
          [report = std::move(operation_result), alive](uint64_t seq, const std::string& error) {
            if (alive->load() && report) {
              report(seq, error);
            }
          },
          std::move(schedule_frame), std::move(renderer), alive));
  auto failed = [native = impl_->native, alive] {
    native->Act([alive](NativeFacade& facade) {
      if (!alive->load()) {
        return;
      }
      facade.queue.Close();
      auto report = facade.operation_result;
      if (report) {
        report(0, "internal asynchronous engine failure; close this instance");
      }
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
          if (release) {
            release();
          }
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
  LoadInput(std::move(json), std::nullopt, width, initial_root_list_count);
}

void Shell::LoadBinary(std::string bytes, std::string data, float width,
                       size_t initial_root_list_count) {
  LoadInput(std::move(bytes), std::move(data), width, initial_root_list_count);
}

void Shell::LoadInput(std::string input, std::optional<std::string> data, float width,
                      size_t initial_root_list_count) {
  impl_->Submit([input = std::move(input), data = std::move(data), width,
                 initial_root_list_count](EngineActor& actor) {
    if (!std::isfinite(width) || width < 160 || width > 4096) {
      return std::string("{\"error\":\"invalid width\"}");
    }
    auto result = data ? actor.assembler->LoadBinary(input, *data, initial_root_list_count)
                       : actor.assembler->Load(input, initial_root_list_count);
    if (result == "{}") {
      actor.width = width;
      actor.loaded = true;
    }
    return result;
  });
}

bool Shell::Consume(PrefetchCache& cache, const std::string& key, std::string_view json,
                    float width) {
  assert(impl_->runners.ui->RunsTasksOnCurrentThread());
  if (!impl_->alive->load() || !impl_->prefetch_eligible || impl_->emit_snapshots ||
      impl_->legacy_measure) {
    return false;
  }
  std::shared_ptr<PrefetchedTemplate> product =
      cache.Consume(key, json, width, impl_->theme, impl_->typed_measure);
  if (!product) {
    return false;
  }
  impl_->prefetch_eligible = false;
  auto seq = ++impl_->sequence;
  auto batch = std::move(product->batch);
  // Install on each owning mailbox before the synchronous renderer can reenter Shell.
  auto native = impl_->native;
  impl_->engine->Act([product, width, native, seq, alive = impl_->alive](EngineActor& actor) {
    actor.assembler = std::move(product->assembler);
    actor.width = width;
    actor.loaded = true;
    native->Act([seq, alive](NativeFacade& facade) {
      if (alive->load() && facade.operation_result) {
        facade.operation_result(seq, {});
      }
    });
  });
  impl_->layout->Act([product](LayoutActor& actor) {
    actor.cache = std::move(product->layout);
    // Keep the same context-free measurer identity for incremental Yoga layout.
    actor.context = nullptr;
  });
  native->ActNow(
      [&](NativeFacade& facade) { facade.queue.Submit({seq, {}, {}, std::move(batch)}, true); });
  return true;
}

void Shell::RegisterComponent(std::string manifest) {
  impl_->Submit([manifest = std::move(manifest)](
                    EngineActor& actor) { return actor.assembler->RegisterComponent(manifest); },
                false);
}

void Shell::UpdateData(std::string patch) {
  impl_->Submit([patch = std::move(patch)](EngineActor& actor) {
    return actor.assembler->UpdateData(patch);
  });
}

void Shell::ApplyListEdit(std::string edit) {
  impl_->Submit([edit = std::move(edit)](EngineActor& actor) {
    return actor.assembler->ApplyListEdit(edit);
  });
}

void Shell::UpdateTheme(std::string snapshot) {
  impl_->theme = snapshot;
  bool eligible = impl_->prefetch_eligible;
  impl_->Submit([snapshot = std::move(snapshot)](
                    EngineActor& actor) { return actor.assembler->UpdateTheme(snapshot); },
                true);
  impl_->prefetch_eligible = eligible;
}

void Shell::SetListWindow(std::string list_id, size_t first, size_t count) {
  impl_->Submit([list_id = std::move(list_id), first, count](EngineActor& actor) {
    return actor.assembler->SetListWindow(list_id, first, count);
  });
}

void Shell::Dispatch(std::string handle, std::string payload) {
  impl_->Submit([handle = std::move(handle), payload = std::move(payload), native = impl_->native,
                 report = impl_->actions, alive = impl_->alive](EngineActor& actor) {
    std::string batch;
    auto result = actor.assembler->Dispatch(handle, payload, &batch);
    if (!batch.empty() && report) {
      native->Act([report, batch = std::move(batch), alive](NativeFacade&) {
        if (alive->load()) {
          report(batch);
        }
      });
    }
    return result;
  });
}

void Shell::Resize(float width) {
  impl_->Submit([width](EngineActor& actor) {
    if (!std::isfinite(width) || width < 160 || width > 4096) {
      return std::string("{\"error\":\"invalid width\"}");
    }
    actor.width = width;
    return std::string("{}");
  });
}

void Shell::Close() {
  assert(impl_->runners.ui->RunsTasksOnCurrentThread());
  impl_->alive->store(false);
  impl_->engine->Close();
  impl_->layout->Close();
  // A host frame callback can run before the queued facade destruction.
  impl_->native->ActNow([](NativeFacade& facade) { facade.queue.Close(); });
  impl_->native->Close();
}
}  // namespace templatex
