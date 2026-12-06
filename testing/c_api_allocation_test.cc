#include <cassert>
#include <cstdlib>
#include <new>

#include "platform/common/templatex_c_api.h"

namespace {
thread_local bool fail_next = false;
}  // namespace

// Deterministic failure at the public handle allocation, before entering Core.
void* operator new(std::size_t size) {
  if (fail_next) {
    fail_next = false;
    throw std::bad_alloc();
  }
  if (auto* pointer = std::malloc(size ? size : 1)) {
    return pointer;
  }
  throw std::bad_alloc();
}

void operator delete(void* pointer) noexcept { std::free(pointer); }

void operator delete(void* pointer, std::size_t) noexcept { std::free(pointer); }

int main() {
  fail_next = true;
  assert(TemplateXEngineCreate() == nullptr && !fail_next);
  fail_next = true;
  assert(TemplateXA2UICreate() == nullptr && !fail_next);
  auto* engine = TemplateXEngineCreate();
  auto* a2ui = TemplateXA2UICreate();
  assert(engine && a2ui);
  TemplateXEngineDestroy(engine);
  TemplateXA2UIDestroy(a2ui);
}
