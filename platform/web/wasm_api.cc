#include "platform/common/templatex_c_api.h"
#include "core/shell/shell.h"
#include <memory>

#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#define TEMPLATEX_WASM_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define TEMPLATEX_WASM_EXPORT
#endif

extern "C" TEMPLATEX_WASM_EXPORT const char* TemplateXWasmGetVersion() {
  return TemplateXGetVersion();
}

#if defined(__EMSCRIPTEN__)
namespace {
class BrowserRunner final : public templatex::TaskRunner {
 public:
  bool Post(templatex::Task task) override {
    auto* pending = new templatex::Task(std::move(task));
    emscripten_async_call([](void* pointer) {
      std::unique_ptr<templatex::Task> owned(static_cast<templatex::Task*>(pointer));
      (*owned)();
    }, pending, 0);
    return true;
  }
  bool RunsTasksOnCurrentThread() const override { return true; }
};
using Commit = void (*)(void*, const char*, const char*);
using Operation = void (*)(void*, unsigned, const char*);
struct Runtime {
  std::unique_ptr<templatex::Shell> shell;
  Runtime(TemplateXTextMeasurer measure, void* measure_context, Commit commit,
          Operation operation, void* commit_context) {
    auto ui = std::make_shared<BrowserRunner>();
    shell = std::make_unique<templatex::Shell>(
      templatex::TaskRunners::Create(templatex::ThreadStrategy::kAllOnUI, ui),
      measure, measure_context, [] {}, [commit, commit_context](templatex::RenderCommit result) {
        commit(commit_context, result.snapshot.c_str(), result.operation_error.c_str());
      }, [operation, commit_context](uint64_t sequence, const std::string& error) {
        operation(commit_context, static_cast<unsigned>(sequence), error.c_str());
      });
  }
};
Runtime* Instance(void* handle) { return static_cast<Runtime*>(handle); }
}
extern "C" TEMPLATEX_WASM_EXPORT void* TemplateXWebCreate(
    TemplateXTextMeasurer measure, void* measure_context, Commit commit,
    Operation operation, void* commit_context) {
  return new Runtime(measure, measure_context, commit, operation, commit_context);
}
extern "C" TEMPLATEX_WASM_EXPORT void TemplateXWebLoad(void* handle, const char* json, float width) {
  Instance(handle)->shell->Load(json, width);
}
extern "C" TEMPLATEX_WASM_EXPORT void TemplateXWebUpdate(void* handle, const char* json) {
  Instance(handle)->shell->UpdateData(json);
}
extern "C" TEMPLATEX_WASM_EXPORT void TemplateXWebDispatch(void* handle, const char* event, const char* payload) {
  Instance(handle)->shell->Dispatch(event, payload);
}
extern "C" TEMPLATEX_WASM_EXPORT void TemplateXWebResize(void* handle, float width) {
  Instance(handle)->shell->Resize(width);
}
extern "C" TEMPLATEX_WASM_EXPORT void TemplateXWebDestroy(void* handle) { delete Instance(handle); }
#endif
