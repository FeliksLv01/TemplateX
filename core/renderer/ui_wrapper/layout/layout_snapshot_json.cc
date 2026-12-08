#include "core/renderer/ui_wrapper/layout/layout_snapshot_json.h"

#include "core/base/logging.h"
#include "core/value/json_value.h"

namespace templatex {
namespace json = templatex_rapidjson;

std::string EncodeLayoutSnapshot(const painting::LayoutNodes& nodes, const LayoutResult& layout,
                                 uint64_t data_revision) {
  // Compatibility output for the current flat platform renderers. This is an
  // encoding of retained Layout records, never input to node reconciliation.
  json::StringBuffer b;
  json::Writer w(b);
  w.StartObject();
  WriteJsonField(w, "revision", data_revision);
  WriteJsonField(w, "height", layout.frames.front().frame.height);
  w.Key("nodes");
  w.StartArray();
  for (const auto& frame : layout.frames) {
    const auto& e = nodes.at(frame.component_id)->data;
    const auto& f = frame.frame;
    const auto type =
        e.type == ComponentType::kCustom ? std::string_view(e.custom_type) : ComponentName(e.type);
    w.StartObject();
    WriteJsonField(w, "id", frame.component_id);
    WriteJsonField(w, "type", type);
    WriteJsonField(w, "text", e.text);
    WriteJsonField(w, "action", e.action);
    if (!e.long_press_action.empty()) {
      WriteJsonField(w, "longPressAction", e.long_press_action);
    }
    WriteJsonField(w, "disabled", e.disabled);
    if (e.type == ComponentType::kImage) {
      WriteJsonField(w, "url", e.url);
      WriteJsonField(w, "description", e.description);
      WriteJsonField(w, "fit", e.fit);
      WriteJsonField(w, "placeholder", e.placeholder);
    }
    if (!e.background_color.empty()) {
      WriteJsonField(w, "backgroundColor", e.background_color);
    }
    if (!e.color.empty()) {
      WriteJsonField(w, "color", e.color);
    }
    if (e.type == ComponentType::kSlider || e.type == ComponentType::kSwitch ||
        e.type == ComponentType::kDivider || e.type == ComponentType::kRichText) {
      WriteJsonField(w, "props", Value(e.Props()));
    }
    if (e.type == ComponentType::kCustom) {
      WriteJsonField(w, "props", Value(e.custom_props.Get()));
    }
    WriteJsonField(w, "fontSize", e.font_size);
    WriteJsonField(w, "fontWeight", e.font_weight);
    WriteJsonField(w, "maxLines", e.max_lines);
    WriteJsonField(w, "textAlign", e.text_align);
    WriteJsonField(w, "lineHeight", e.line_height);
    WriteJsonField(w, "letterSpacing", e.letter_spacing);
    WriteJsonField(w, "padding", e.layout.padding);
    WriteJsonField(w, "x", f.x);
    WriteJsonField(w, "y", f.y);
    WriteJsonField(w, "width", f.width);
    WriteJsonField(w, "height", f.height);
    w.EndObject();
  }
  w.EndArray();
  w.EndObject();
  return {b.GetString(), b.GetSize()};
}

std::string EncodeLegacyTextMeasureRequest(const ElementData& data) {
  json::StringBuffer b;
  json::Writer w(b);
  w.StartObject();
  if (data.type == ComponentType::kRichText) {
    WriteJsonField(w, "spans", data.RichSpans().Snapshot());
  }
  WriteJsonField(w, "text",
                 data.type == ComponentType::kTextField ? " " : std::string_view(data.text));
  WriteJsonField(w, "fontSize", data.font_size);
  WriteJsonField(w, "fontWeight", data.font_weight);
  WriteJsonField(w, "maxLines", data.type == ComponentType::kTextField ? 1 : data.max_lines);
  WriteJsonField(w, "textAlign", data.text_align);
  WriteJsonField(w, "lineHeight", data.line_height);
  WriteJsonField(w, "letterSpacing", data.letter_spacing);
  w.EndObject();
  return {b.GetString(), b.GetSize()};
}

std::string EncodeRichSpansJson(const ElementData& data) {
  json::StringBuffer buffer;
  json::Writer writer(buffer);
  WriteJsonValue(writer, data.RichSpans().Snapshot());
  return {buffer.GetString(), buffer.GetSize()};
}

std::string EncodeLayoutError(std::string_view message) {
  Log(LogLevel::kError, message);
  return EncodeErrorJson(message);
}
}  // namespace templatex
