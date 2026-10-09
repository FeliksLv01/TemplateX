#include <dispatch/dispatch.h>
#include <pthread.h>

#include <memory>
#include <utility>

#include "core/shell/shell.h"
#include "platform/apple/templatex_swift.h"
#include "platform/common/callback_renderer.h"
#include "platform/common/render_batch.h"

namespace {
struct Context {
  void* value;
  TemplateXAppleCommit commit;
  TemplateXAppleOperation operation;
  TemplateXAppleRelease release;
  TemplateXAppleScheduleFrame frame;
  Context(void* v, TemplateXAppleCommit c, TemplateXAppleOperation o, TemplateXAppleRelease r,
          TemplateXAppleScheduleFrame f)
      : value(v), commit(c), operation(o), release(r), frame(f) {}
  Context(const Context&) = delete;
  Context(Context&& other) noexcept
      : value(other.value),
        commit(other.commit),
        operation(other.operation),
        release(std::exchange(other.release, nullptr)),
        frame(other.frame) {}
  ~Context() {
    try {
      if (release) release(value);
    } catch (...) {
    }
  }
};

class MainRunner final : public templatex::TaskRunner {
 public:
  bool Post(templatex::Task task) override {
    auto* pending = new templatex::Task(std::move(task));
    dispatch_async_f(dispatch_get_main_queue(), pending, [](void* pointer) {
      std::unique_ptr<templatex::Task> owned(static_cast<templatex::Task*>(pointer));
      (*owned)();
    });
    return true;
  }
  bool RunsTasksOnCurrentThread() const override { return pthread_main_np() != 0; }
};
struct Runtime {
  std::shared_ptr<Context> context;
  std::unique_ptr<templatex::Shell> shell;
  Runtime(std::shared_ptr<Context> retained_context, templatex::TextMeasureCallback measure,
          bool debug_snapshots, TemplateXAppleApply apply)
      : context(std::move(retained_context)) {
    auto ui = std::make_shared<MainRunner>();
    auto runners = templatex::TaskRunners::Create(templatex::ThreadStrategy::kMostOnEngine, ui);
    auto retained = context;
    auto renderer = std::make_shared<templatex::CallbackRenderer>(
        [retained, apply](const templatex::RenderBatch& batch) {
          const auto payload = templatex::EncodeRenderBatch(batch);
          return apply && apply(retained->value, payload.c_str())
                     ? templatex::Status::Ok()
                     : templatex::Status::Internal("Apple renderer failed");
        });
    shell = std::make_unique<templatex::Shell>(
        runners, measure, context->value, [retained] {},
        [retained, debug_snapshots](templatex::RenderCommit result) {
          if (debug_snapshots)
            retained->commit(retained->value, result.snapshot.c_str(),
                             result.operation_error.c_str());
          else if (!result.snapshot.empty())
            retained->operation(retained->value, result.request_id, result.snapshot.c_str());
        },
        [retained](uint64_t sequence, const std::string& error) {
          retained->operation(retained->value, sequence, error.c_str());
        },
        [retained](templatex::Task task) {
          auto* pending = new templatex::Task(std::move(task));
          retained->frame(
              retained->value,
              [](void* pointer) {
                std::unique_ptr<templatex::Task> owned(static_cast<templatex::Task*>(pointer));
                (*owned)();
              },
              pending);
        },
        debug_snapshots, debug_snapshots ? nullptr : renderer);
  }
};
Runtime* Instance(void* handle) { return static_cast<Runtime*>(handle); }
template <typename Operation>
void Invoke(void* handle, Operation operation) noexcept {
  if (!handle) return;
  auto* runtime = Instance(handle);
  auto retained = runtime->context;
  try {
    operation(*runtime->shell);
  } catch (...) {
    try {
      runtime->shell->Close();
    } catch (...) {
    }
    try {
      retained->operation(retained->value, 0, "internal Apple engine failure; close this instance");
    } catch (...) {
    }
  }
}
}  // namespace

extern "C" void* TemplateXAppleAsyncCreate(void* context, templatex::TextMeasureCallback measure,
                                           TemplateXAppleCommit commit,
                                           TemplateXAppleOperation operation,
                                           TemplateXAppleRelease release,
                                           TemplateXAppleScheduleFrame frame, bool debug_snapshots,
                                           TemplateXAppleApply apply) {
  Context owned(context, commit, operation, release, frame);
  try {
    if (!commit || !operation || !frame || (!debug_snapshots && !apply)) return nullptr;
    return new Runtime(std::make_shared<Context>(std::move(owned)), measure, debug_snapshots,
                       apply);
  } catch (...) {
    return nullptr;
  }
}
extern "C" void TemplateXAppleAsyncLoad(void* handle, const char* json, float width) {
  Invoke(handle, [&](auto& shell) { shell.Load(json ? json : "", width); });
}
extern "C" void TemplateXAppleAsyncRegisterComponent(void* handle, const char* manifest) {
  Invoke(handle, [&](auto& shell) { shell.RegisterComponent(manifest ? manifest : ""); });
}
extern "C" void TemplateXAppleAsyncUpdateTheme(void* handle, const char* snapshot) {
  Invoke(handle, [&](auto& shell) { shell.UpdateTheme(snapshot ? snapshot : ""); });
}
extern "C" void TemplateXAppleAsyncUpdate(void* handle, const char* patch) {
  Invoke(handle, [&](auto& shell) { shell.UpdateData(patch ? patch : ""); });
}
extern "C" void TemplateXAppleAsyncDispatch(void* handle, const char* event, const char* payload) {
  Invoke(handle,
         [&](auto& shell) { shell.Dispatch(event ? event : "", payload ? payload : "{}"); });
}
extern "C" void TemplateXAppleAsyncResize(void* handle, float width) {
  Invoke(handle, [&](auto& shell) { shell.Resize(width); });
}
extern "C" void TemplateXAppleAsyncSetListWindow(void* handle, const char* list_id, size_t first,
                                                 size_t count) {
  Invoke(handle, [&](auto& shell) { shell.SetListWindow(list_id ? list_id : "", first, count); });
}
extern "C" void TemplateXAppleAsyncDestroy(void* handle) { delete Instance(handle); }
