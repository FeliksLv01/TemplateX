#ifndef TEMPLATEX_CORE_SHELL_SHELL_H_
#define TEMPLATEX_CORE_SHELL_SHELL_H_

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "core/base/threading/task_runner.h"
#include "core/layout/text_measure.h"
#include "core/shell/ui_operation_queue.h"

namespace templatex {
class PrefetchCache;

// UI-thread entry point. No JS runner. Host loops must outlive queued teardown.
// Text measurer/context must remain valid until the layout actor is destroyed;
// release_measure runs on that actor's runner after its final in-flight task.
class Shell final {
 public:
  Shell(TaskRunners runners, TextMeasureCallback measure, void* context,
        std::function<void()> release_measure, std::function<void(RenderCommit)> apply,
        std::function<void(uint64_t, const std::string&)> operation_result = {},
        std::function<void(Task)> schedule_frame = {}, bool emit_snapshots = false,
        std::shared_ptr<Renderer> renderer = {});
  Shell(TaskRunners runners, TextMeasureCallback measure, void* context,
        std::function<void()> release_measure, std::function<void(RenderCommit)> apply,
        std::function<void(uint64_t, const std::string&)> operation_result,
        std::function<void(Task)> schedule_frame, bool emit_snapshots,
        std::shared_ptr<Renderer> renderer, TXTypedTextMeasurer typed,
        std::function<void(const std::string&)> actions = {});
  ~Shell();
  Shell(const Shell&) = delete;
  Shell& operator=(const Shell&) = delete;
  void Load(std::string json, float width);
  void Load(std::string json, float width, size_t initial_root_list_count);
  void LoadBinary(std::string bytes, std::string data, float width,
                  size_t initial_root_list_count = 0);
  // Prefetched measurement must use the same, context-independent sizing policy.
  bool Consume(PrefetchCache& cache, const std::string& key, std::string_view json, float width);
  void RegisterComponent(std::string manifest);
  void UpdateData(std::string patch);
  void ApplyListEdit(std::string patch);
  void UpdateTheme(std::string snapshot);
  void SetListWindow(std::string list_id, size_t first, size_t count);
  void Dispatch(std::string event_handle, std::string payload = "{}");
  void Resize(float width);
  void Close();

 private:
  void LoadInput(std::string input, std::optional<std::string> data, float width,
                 size_t initial_root_list_count);
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_SHELL_SHELL_H_
