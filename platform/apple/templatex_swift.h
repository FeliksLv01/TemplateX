#ifndef TEMPLATEX_PLATFORM_APPLE_TEMPLATEX_SWIFT_H_
#define TEMPLATEX_PLATFORM_APPLE_TEMPLATEX_SWIFT_H_

#include <cstdint>
#include <memory>
#include <string>

#include "core/layout/text_measure.h"
#include "platform/common/templatex_c_api.h"

namespace templatex {
// Swift imports this small value facade; copies retain the same template instance.
// Callers serialize access. Internal parsers and Yoga are not exposed to Swift.
class Runtime final {
 public:
  Runtime() noexcept;
  std::string registerComponent(const std::string& manifest) noexcept;
  std::string load(const std::string& json) noexcept;
  std::string updateData(const std::string& patch) noexcept;
  std::string updateTheme(const std::string& snapshot) noexcept;
  std::string setListWindow(const std::string& list_id, size_t first, size_t count) noexcept;
  std::string dispatch(const std::string& handle, const std::string& payload) noexcept;
  std::string render(float width) noexcept;
  std::string renderTyped(float width, TXTypedTextMeasurer measure) noexcept;
  std::string renderMeasured(float width, TextMeasureCallback measure) noexcept;

 private:
  std::shared_ptr<TemplateXEngine> instance_;
};

// iOS hosts pass complete A2UI messages here after handling transport framing.
// This owns no UIKit, network state, or stream buffers.
class A2UIProcessor final {
 public:
  A2UIProcessor() noexcept;
  std::string applyMessage(const std::string& message) noexcept;
  std::string event(const std::string& component_id) const noexcept;
  bool reset() noexcept;

  void close() noexcept { surface_.reset(); }

 private:
  std::shared_ptr<TemplateXA2UIProcessor> surface_;
};

}  // namespace templatex

// Small C-callable boundary for asynchronous Shell ownership. The synchronous
// Swift/C++ Runtime above stays available for direct interop consumers.
extern "C" {
typedef void (*TemplateXAppleCommit)(void*, const char*, const char*);
typedef bool (*TemplateXAppleApply)(void*, const char*);
typedef void (*TXAppleActions)(void*, const char*);
typedef void (*TemplateXAppleOperation)(void*, uint64_t, const char*);
typedef void (*TemplateXAppleRelease)(void*);
typedef void (*TemplateXAppleScheduleFrame)(void*, void (*)(void*), void*);

// Views borrow the immutable Core batch and are valid only during the callback.
struct TXAppleString {
  const uint8_t* bytes;
  size_t count;
};

enum TXAppleValueKind {
  TXAppleNull,
  TXAppleBool,
  TXAppleNumber,
  TXAppleText,
  TXAppleArray,
  TXAppleObject
};

struct TXAppleValue {
  TXAppleValueKind kind;
  TXAppleString key;
  TXAppleString text;
  double number;
  size_t children;
};

enum TXAppleOpKind {
  TXAppleCreate,
  TXAppleProperty,
  TXAppleEvent,
  TXAppleInsert,
  TXAppleRemove,
  TXAppleDelete,
  TXAppleRoot,
  TXAppleLayout,
  TXAppleSize
};

struct TXAppleOp {
  TXAppleOpKind kind;
  TXAppleString id;
  TXAppleString argument;
  bool style;
  bool hasValue;
  size_t index;
  float x;
  float y;
  float width;
  float height;
};

typedef bool (*TXAppleApplyBatch)(void*, const TXAppleOp*, size_t, const TXAppleValue*, size_t);
void* TemplateXAppleAsyncCreateWithBatch(void* context, templatex::TextMeasureCallback measure,
                                         TemplateXAppleCommit commit,
                                         TemplateXAppleOperation operation,
                                         TemplateXAppleRelease release,
                                         TemplateXAppleScheduleFrame frame, bool debug_snapshots,
                                         TXAppleApplyBatch apply);
void* TemplateXAppleAsyncCreateTyped(void* context, TXTypedTextMeasurer measure,
                                     TemplateXAppleCommit commit, TemplateXAppleOperation operation,
                                     TemplateXAppleRelease release,
                                     TemplateXAppleScheduleFrame frame, bool debug_snapshots,
                                     TXAppleApplyBatch apply);
void* TemplateXAppleAsyncCreateTypedWithActions(void* context, TXTypedTextMeasurer measure,
                                                TemplateXAppleCommit commit,
                                                TemplateXAppleOperation operation,
                                                TemplateXAppleRelease release,
                                                TemplateXAppleScheduleFrame frame,
                                                bool debug_snapshots, TXAppleApplyBatch apply,
                                                TXAppleActions actions);
void* TemplateXAppleAsyncCreate(void* context, templatex::TextMeasureCallback measure,
                                TemplateXAppleCommit commit, TemplateXAppleOperation operation,
                                TemplateXAppleRelease release, TemplateXAppleScheduleFrame frame,
                                bool debug_snapshots, TemplateXAppleApply apply);
uint64_t TXAppleReserveBinary(const char* key, const void* bytes, size_t size, const char* data);
bool TXApplePrepareBinary(const char* key, uint64_t ticket, const void* bytes, size_t size,
                          const char* data, float width, size_t count, const char* theme,
                          TXTypedTextMeasurer measure);
void TXAppleLoadBinary(void* handle, const char* key, const void* bytes, size_t size,
                       const char* data, float width, bool prefetch);
uint64_t TXAppleReservePrefetch(const char* key, const char* json);
bool TXApplePrepare(const char* key, uint64_t ticket, const char* json, float width, size_t count,
                    const char* theme, TXTypedTextMeasurer measure);
void TXAppleCancelPrefetch(const char* key);
void TXAppleClearPrefetch();
void TXAppleLoadPrefetched(void* handle, const char* key, const char* json, float width);
void TemplateXAppleAsyncLoad(void* handle, const char* json, float width);
void TemplateXAppleAsyncRegisterComponent(void* handle, const char* manifest);
void TemplateXAppleAsyncListEdit(void* handle, const char* edit);
void TemplateXAppleAsyncUpdate(void* handle, const char* patch);
void TemplateXAppleAsyncUpdateTheme(void* handle, const char* snapshot);
void TemplateXAppleAsyncDispatch(void* handle, const char* event, const char* payload);
void TemplateXAppleAsyncResize(void* handle, float width);
void TemplateXAppleAsyncSetListWindow(void* handle, const char* list_id, size_t first,
                                      size_t count);
void TemplateXAppleAsyncDestroy(void* handle);
}

#endif  // TEMPLATEX_PLATFORM_APPLE_TEMPLATEX_SWIFT_H_
