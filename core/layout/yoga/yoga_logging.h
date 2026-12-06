#ifndef TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LOGGING_H_
#define TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LOGGING_H_

#include "third_party/yoga/templatex_yoga.h"

namespace templatex {
// Install only on TemplateX-owned configs; never mutate Yoga's global defaults.
void ConfigureYogaLogging(TemplateXYGConfigRef config);
}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LOGGING_H_
