#pragma once

#include "third_party/yoga/templatex_yoga.h"

namespace templatex {
// Install only on TemplateX-owned configs; never mutate Yoga's global defaults.
void ConfigureYogaLogging(TemplateXYGConfigRef config);
}
