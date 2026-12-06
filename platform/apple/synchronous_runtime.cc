#include "platform/apple/templatex_swift.h"

namespace templatex {
namespace {
// C handles enforce callback reentry rules; this facade only copies responses
// and retains ownership across Swift value copies. Empty output is an error if
// even allocating an owned error response fails. Never unwind into Swift.
template <class Operation>
std::string Response(Operation operation) noexcept {
  try {
    return operation();
  } catch (...) {
    return {};
  }
}
}  // namespace

Runtime::Runtime() noexcept {
  try {
    instance_.reset(TemplateXEngineCreate(), TemplateXEngineDestroy);
  } catch (...) {
  }
}

std::string Runtime::registerComponent(const std::string& value) noexcept {
  return Response([instance = instance_, &value] {
    return TemplateXRegisterComponent(instance.get(), value.c_str());
  });
}

std::string Runtime::load(const std::string& value) noexcept {
  return Response(
      [instance = instance_, &value] { return TemplateXLoad(instance.get(), value.c_str()); });
}

std::string Runtime::updateData(const std::string& value) noexcept {
  return Response([instance = instance_, &value] {
    return TemplateXUpdateData(instance.get(), value.c_str());
  });
}

std::string Runtime::updateTheme(const std::string& value) noexcept {
  return Response([instance = instance_, &value] {
    return TemplateXUpdateTheme(instance.get(), value.c_str());
  });
}

std::string Runtime::setListWindow(const std::string& list_id, size_t first,
                                   size_t count) noexcept {
  return Response([instance = instance_, &list_id, first, count] {
    return TemplateXSetListWindow(instance.get(), list_id.c_str(), first, count);
  });
}

std::string Runtime::dispatch(const std::string& handle, const std::string& payload) noexcept {
  return Response([instance = instance_, &handle, &payload] {
    return TemplateXDispatchEvent(instance.get(), handle.c_str(), payload.c_str());
  });
}

std::string Runtime::render(float width) noexcept {
  return Response([instance = instance_, width] { return TemplateXRender(instance.get(), width); });
}

std::string Runtime::renderMeasured(float width, TextMeasureCallback measure) noexcept {
  return Response([instance = instance_, width, measure] {
    return TemplateXRenderWithTextMeasurer(instance.get(), width, measure, nullptr);
  });
}

std::string Runtime::renderTyped(float width, TXTypedTextMeasurer measure) noexcept {
  return Response([instance = instance_, width, measure] {
    return TemplateXRenderWithTypedTextMeasurer(instance.get(), width, measure, nullptr);
  });
}

A2UIProcessor::A2UIProcessor() noexcept { reset(); }

std::string A2UIProcessor::applyMessage(const std::string& value) noexcept {
  return Response(
      [surface = surface_, &value] { return TemplateXA2UIApply(surface.get(), value.c_str()); });
}

std::string A2UIProcessor::event(const std::string& value) const noexcept {
  return Response(
      [surface = surface_, &value] { return TemplateXA2UIEvent(surface.get(), value.c_str()); });
}

bool A2UIProcessor::reset() noexcept {
  try {
    std::shared_ptr<TemplateXA2UIProcessor> next(TemplateXA2UICreate(), TemplateXA2UIDestroy);
    if (!next) {
      return false;
    }
    surface_ = std::move(next);
    return true;
  } catch (...) {
    return false;
  }
}
}  // namespace templatex
