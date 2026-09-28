#pragma once

#include "core/document/document.h"
#include "core/a2ui/demo_surface.h"
#include "platform/common/templatex_logging.h"
#include <memory>
#include <cstdint>
#include <string>

namespace templatex {
// Swift imports this small value facade; copies retain the same document instance.
// Callers serialize access. Internal parsers and Yoga are not exposed to Swift.
class Runtime final {
 public:
  Runtime() : document_(std::make_shared<TemplateDocument>()) {}
  std::string registerComponent(const std::string& manifest) { return document_->RegisterComponent(manifest); }
  std::string load(const std::string& json) { return document_->Load(json); }
  std::string updateData(const std::string& patch) { return document_->UpdateData(patch); }
  std::string dispatch(const std::string& handle, const std::string& payload) {
    return document_->Dispatch(handle, payload);
  }
  std::string render(float width) { return document_->Render(width); }
  std::string renderMeasured(float width, TextMeasureCallback measure) {
    return document_->Render(width, measure);
  }

 private:
  std::shared_ptr<TemplateDocument> document_;
};

// iOS hosts pass complete A2UI messages here after handling transport framing.
// This owns no UIKit, network state, or stream buffers.
class A2UIProcessor final {
 public:
  A2UIProcessor() : surface_(std::make_shared<A2UIDemoSurface>()) {}
  std::string applyMessage(const std::string& message) { return surface_->Apply(message); }
  std::string event(const std::string& component_id) const { return surface_->Event(component_id); }
  void reset() { surface_ = std::make_shared<A2UIDemoSurface>(); }

 private:
  std::shared_ptr<A2UIDemoSurface> surface_;
};

}  // namespace templatex

// Small C-callable boundary for asynchronous Shell ownership. The synchronous
// Swift/C++ Runtime above stays available for direct interop consumers.
extern "C" {
typedef void (*TemplateXAppleCommit)(void*, const char*, const char*);
typedef void (*TemplateXAppleOperation)(void*, uint64_t, const char*);
typedef void (*TemplateXAppleRelease)(void*);
typedef void (*TemplateXAppleScheduleFrame)(void*, void (*)(void*), void*);
void* TemplateXAppleAsyncCreate(void* context, templatex::TextMeasureCallback measure,
                                TemplateXAppleCommit commit, TemplateXAppleOperation operation,
                                TemplateXAppleRelease release, TemplateXAppleScheduleFrame frame,
                                bool snapshot_compatibility);
void TemplateXAppleAsyncLoad(void* handle, const char* json, float width);
void TemplateXAppleAsyncRegisterComponent(void* handle, const char* manifest);
void TemplateXAppleAsyncUpdate(void* handle, const char* patch);
void TemplateXAppleAsyncDispatch(void* handle, const char* event, const char* payload);
void TemplateXAppleAsyncResize(void* handle, float width);
void TemplateXAppleAsyncDestroy(void* handle);
}
