#pragma once

#include "core/document/card.h"
#include <memory>
#include <cstdint>
#include <string>

namespace templatex {
// Swift imports this small value facade; copies retain the same card instance.
// Callers serialize access. Internal parsers and Yoga are not exposed to Swift.
class Runtime final {
 public:
  Runtime() : card_(std::make_shared<Card>()) {}
  std::string load(const std::string& json) { return card_->Load(json); }
  std::string updateData(const std::string& patch) { return card_->UpdateData(patch); }
  std::string dispatch(const std::string& handle, const std::string& payload) {
    return card_->Dispatch(handle, payload);
  }
  std::string render(float width) { return card_->Render(width); }
  std::string renderMeasured(float width, TextMeasureCallback measure) {
    return card_->Render(width, measure);
  }

 private:
  std::shared_ptr<Card> card_;
};

}  // namespace templatex

// Small C-callable boundary for asynchronous Shell ownership. The synchronous
// Swift/C++ Runtime above stays available for direct interop consumers.
extern "C" {
typedef void (*TemplateXAppleCommit)(void*, const char*, const char*);
typedef void (*TemplateXAppleOperation)(void*, uint64_t, const char*);
typedef void (*TemplateXAppleRelease)(void*);
void* TemplateXAppleAsyncCreate(void* context, templatex::TextMeasureCallback measure,
                                TemplateXAppleCommit commit, TemplateXAppleOperation operation,
                                TemplateXAppleRelease release);
void TemplateXAppleAsyncLoad(void* handle, const char* json, float width);
void TemplateXAppleAsyncUpdate(void* handle, const char* patch);
void TemplateXAppleAsyncDispatch(void* handle, const char* event, const char* payload);
void TemplateXAppleAsyncResize(void* handle, float width);
void TemplateXAppleAsyncDestroy(void* handle);
}
