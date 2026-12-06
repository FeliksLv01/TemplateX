#ifndef TEMPLATEX_CORE_LAYOUT_TEXT_MEASURE_H_
#define TEMPLATEX_CORE_LAYOUT_TEXT_MEASURE_H_

#include <stddef.h>
#include <stdint.h>

// Borrowed UTF-8 bytes valid only during the measurement callback.
enum TXTextAlignment { TXTextLeft, TXTextCenter, TXTextRight };

typedef struct TXTextMeasureSpec {
  const char* text;
  size_t text_length;
  float font_size;
  int32_t font_weight;
  int32_t max_lines;
  uint8_t text_align;
  float line_height;
  float letter_spacing;
  uint8_t rich;  // When set, text contains the resolved spans JSON array.
} TXTextMeasureSpec;

typedef void (*TXTypedTextMeasurer)(void*, const TXTextMeasureSpec*, float, int, float, int, float*,
                                    float*);

#ifdef __cplusplus
namespace templatex {
// Synchronous, render-call-scoped callback; must not throw or re-enter the engine.
// JSON contains evaluated text/fontSize/fontWeight/maxLines. Constraints are logical
// units; mode: 0=undefined (ignore bound), 1=exactly, 2=at most. Return NaN on failure.
using TextMeasureCallback = void (*)(void* context, const char* json, float width, int width_mode,
                                     float height, int height_mode, float* measured_width,
                                     float* measured_height);
}  // namespace templatex
#endif

#endif  // TEMPLATEX_CORE_LAYOUT_TEXT_MEASURE_H_
