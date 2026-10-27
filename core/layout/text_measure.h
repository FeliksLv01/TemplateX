#pragma once

namespace templatex {
// Synchronous, render-call-scoped callback; must not throw or re-enter the engine.
// JSON contains evaluated text/fontSize/fontWeight/maxLines. Constraints are logical
// units; mode: 0=undefined (ignore bound), 1=exactly, 2=at most. Return NaN on failure.
using TextMeasureCallback = void (*)(void* context, const char* json, float width,
                                    int width_mode, float height, int height_mode,
                                    float* measured_width, float* measured_height);
}
