#ifndef TEMPLATEX_CORE_A2UI_DEMO_SURFACE_H_
#define TEMPLATEX_CORE_A2UI_DEMO_SURFACE_H_

#include <memory>
#include <string>
#include <string_view>

namespace templatex {

// A deliberately small v0.9.1 Basic Catalog adapter for the integration demo.
// Calls are serialized. JSON errors never escape the C/WASM boundary.
class A2UIDemoSurface final {
 public:
  A2UIDemoSurface();
  ~A2UIDemoSurface();
  std::string Apply(std::string_view message);
  std::string Event(std::string_view component_id) const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_A2UI_DEMO_SURFACE_H_
