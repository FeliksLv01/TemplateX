#include "platform/apple/templatex_swift.h"
#include "core/shell/shell.h"
#include "platform/common/render_batch.h"
#include <dispatch/dispatch.h>
#include <pthread.h>
#include <memory>

namespace {
struct Context {
  void* value;
  TemplateXAppleCommit commit;
  TemplateXAppleOperation operation;
  TemplateXAppleRelease release;
  TemplateXAppleScheduleFrame frame;
  Context(void* v, TemplateXAppleCommit c, TemplateXAppleOperation o, TemplateXAppleRelease r, TemplateXAppleScheduleFrame f)
      : value(v), commit(c), operation(o), release(r), frame(f) {}
  ~Context() { if (release) release(value); }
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
  Runtime(void* value, templatex::TextMeasureCallback measure,
          TemplateXAppleCommit commit, TemplateXAppleOperation operation, TemplateXAppleRelease release, TemplateXAppleScheduleFrame frame,
          bool snapshot_compatibility)
      : context(std::make_shared<Context>(value, commit, operation, release, frame)) {
    auto ui = std::make_shared<MainRunner>();
    auto runners = templatex::TaskRunners::Create(templatex::ThreadStrategy::kMostOnEngine, ui);
    auto retained = context;
    shell = std::make_unique<templatex::Shell>(runners, measure, value,
      [retained] {}, [retained, snapshot_compatibility](templatex::RenderCommit result) {
        const auto payload = snapshot_compatibility ? std::move(result.snapshot) : templatex::EncodeRenderBatch(result.batch);
        const auto& error = snapshot_compatibility ? result.operation_error : result.snapshot;
        retained->commit(retained->value, payload.c_str(), error.c_str());
      }, [retained](uint64_t sequence, const std::string& error) {
        retained->operation(retained->value, sequence, error.c_str());
      }, [retained](templatex::Task task) {
        auto* pending = new templatex::Task(std::move(task));
        retained->frame(retained->value, [](void* pointer) {
          std::unique_ptr<templatex::Task> owned(static_cast<templatex::Task*>(pointer)); (*owned)();
        }, pending);
      }, snapshot_compatibility);
  }
};
Runtime* Instance(void* handle) { return static_cast<Runtime*>(handle); }
}

extern "C" void* TemplateXAppleAsyncCreate(void* context, templatex::TextMeasureCallback measure,
                                             TemplateXAppleCommit commit, TemplateXAppleOperation operation,
                                             TemplateXAppleRelease release, TemplateXAppleScheduleFrame frame,
                                             bool snapshot_compatibility) {
  return new Runtime(context, measure, commit, operation, release, frame, snapshot_compatibility);
}
extern "C" void TemplateXAppleAsyncLoad(void* handle, const char* json, float width) {
  Instance(handle)->shell->Load(json, width);
}
extern "C" void TemplateXAppleAsyncRegisterComponent(void* handle, const char* manifest) {
  Instance(handle)->shell->RegisterComponent(manifest);
}
extern "C" void TemplateXAppleAsyncUpdate(void* handle, const char* patch) {
  Instance(handle)->shell->UpdateData(patch);
}
extern "C" void TemplateXAppleAsyncDispatch(void* handle, const char* event, const char* payload) {
  Instance(handle)->shell->Dispatch(event, payload);
}
extern "C" void TemplateXAppleAsyncResize(void* handle, float width) { Instance(handle)->shell->Resize(width); }
extern "C" void TemplateXAppleAsyncDestroy(void* handle) { delete Instance(handle); }
