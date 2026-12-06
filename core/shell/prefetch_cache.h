#ifndef TEMPLATEX_CORE_SHELL_PREFETCH_CACHE_H_
#define TEMPLATEX_CORE_SHELL_PREFETCH_CACHE_H_

#include <list>
#include <mutex>
#include <unordered_map>

#include "core/renderer/template_assembler.h"

namespace templatex {
// The typed measurer must accept a null context and be independent of host views.
struct PrefetchedTemplate {
  std::string json;
  std::string theme;
  float width;
  TXTypedTextMeasurer measurer;
  std::unique_ptr<TemplateAssembler> assembler;
  std::unique_ptr<LayoutContext> layout;
  RenderBatch batch;
};

class PrefetchCache final {
 public:
  // Reserve before posting to the worker so cancellation and replacement also
  // invalidate work that has not started. Tickets are local to this cache.
  uint64_t Reserve(std::string key);
  bool Prepare(const std::string& key, uint64_t ticket, std::string json, float width,
               size_t initial_count, std::string theme, TXTypedTextMeasurer measurer);
  bool PrepareBinary(const std::string& key, uint64_t ticket, std::string bytes, std::string data,
                     float width, size_t initial_count, std::string theme,
                     TXTypedTextMeasurer measurer);
  static std::string BinaryIdentity(std::string_view bytes, std::string_view data);
  std::unique_ptr<PrefetchedTemplate> Consume(const std::string& key, std::string_view json,
                                              float width, std::string_view theme,
                                              TXTypedTextMeasurer measurer);
  void Cancel(const std::string& key);
  void Clear();
  static std::string Key(std::string_view explicit_key, std::string_view json);

 private:
  bool PrepareInput(const std::string& key, uint64_t ticket, std::string input, float width,
                    size_t count, std::string theme, TXTypedTextMeasurer measurer,
                    size_t binary_size);
  // Requires mutex_. Caller releases the returned product outside the lock.
  std::unique_ptr<PrefetchedTemplate> RemoveReady(const std::string& key);
  std::mutex mutex_;
  uint64_t sequence_ = 0;
  std::unordered_map<std::string, uint64_t> pending_;
  std::list<std::pair<std::string, std::unique_ptr<PrefetchedTemplate>>> ready_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_SHELL_PREFETCH_CACHE_H_
