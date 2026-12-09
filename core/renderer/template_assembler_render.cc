#include <cmath>

#include "core/renderer/template_assembler_internal.h"
#include "core/value/json_value.h"

namespace templatex {

using namespace assembler_internal;
namespace json = templatex_rapidjson;

std::string TemplateAssembler::RenderTree() const {
  try {
    if (!impl_->loaded) {
      Fail("no template loaded");
    }
    json::StringBuffer buffer;
    json::Writer<json::StringBuffer> writer(buffer);
    auto optional = [&](const char* name, const std::optional<float>& value) {
      if (value) {
        writer.Key(name);
        writer.Double(*value);
      }
    };
    std::function<void(const Element&)> encode = [&](const Element& node) {
      const auto& entry = node;
      auto type = entry.type == ComponentType::kCustom ? std::string_view(entry.custom_type)
                                                       : ComponentName(entry.type);
      writer.StartObject();
      writer.Key("id");
      writer.String(entry.id.data(), entry.id.size());
      writer.Key("type");
      writer.String(type.data(), type.size());
      writer.Key("text");
      writer.String(entry.text.data(), entry.text.size());
      writer.Key("action");
      writer.String(entry.action.data(), entry.action.size());
      if (!entry.long_press_action.empty()) {
        writer.Key("longPressAction");
        writer.String(entry.long_press_action.data(), entry.long_press_action.size());
      }
      writer.Key("disabled");
      writer.Bool(entry.disabled);
      writer.Key("fontSize");
      writer.Double(entry.font_size);
      writer.Key("fontWeight");
      writer.Int(entry.font_weight);
      writer.Key("maxLines");
      writer.Int(entry.max_lines);
      writer.Key("textAlign");
      const auto align_name = EnumName(entry.text_align);
      writer.String(align_name.data(), align_name.size());
      writer.Key("lineHeight");
      writer.Double(entry.line_height);
      writer.Key("letterSpacing");
      writer.Double(entry.letter_spacing);
      if (entry.type == ComponentType::kImage) {
        writer.Key("url");
        writer.String(entry.url.data(), entry.url.size());
        writer.Key("description");
        writer.String(entry.description.data(), entry.description.size());
        writer.Key("fit");
        const auto fit_name = EnumName(entry.fit);
        writer.String(fit_name.data(), fit_name.size());
        writer.Key("placeholder");
        writer.String(entry.placeholder.data(), entry.placeholder.size());
      }
      if (!entry.background_color.empty()) {
        writer.Key("backgroundColor");
        writer.String(entry.background_color.data(), entry.background_color.size());
      }
      if (!entry.color.empty()) {
        writer.Key("color");
        writer.String(entry.color.data(), entry.color.size());
      }
      if (entry.type == ComponentType::kCustom) {
        writer.Key("props");
        WriteJsonValue(writer, Value(entry.custom_props.Get()));
      }
      if (entry.type == ComponentType::kSlider || entry.type == ComponentType::kSwitch ||
          entry.type == ComponentType::kDivider || entry.type == ComponentType::kRichText ||
          entry.type == ComponentType::kTabs ||
          (entry.type == ComponentType::kList && entry.virtual_list)) {
        writer.Key("props");
        WriteJsonValue(writer, Value(entry.Props()));
      }
      const auto& style = node.layout;
      writer.Key("style");
      writer.StartObject();
      writer.Key("display");
      writer.String(style.display_none ? "none" : "flex");
      writer.Key("opacity");
      writer.Double(entry.opacity);
      writer.Key("position");
      writer.String(style.absolute ? "absolute" : "relative");
      const char* inset_names[] = {"top", "right", "bottom", "left"};
      for (size_t i = 0; i < 4; ++i) {
        optional(inset_names[i], style.inset[i]);
      }
      optional("width", style.width);
      optional("height", style.height);
      optional("minWidth", style.min_width);
      optional("minHeight", style.min_height);
      optional("maxWidth", style.max_width);
      optional("maxHeight", style.max_height);
      optional("aspectRatio", style.aspect_ratio);
      for (const auto& [name, value] : entry.BorderStyles()) {
        writer.Key(name.c_str());
        WriteJsonValue(writer, value);
      }
      writer.Key("overflow");
      const auto overflow_name = EnumName(entry.overflow);
      writer.String(overflow_name.data(), overflow_name.size());
      writer.Key("flexGrow");
      writer.Double(style.flex_grow);
      writer.Key("flexShrink");
      writer.Double(style.flex_shrink);
      writer.Key("flexDirection");
      writer.String(style.flex_direction == FlexDirection::kRow ? "row" : "column");
      writer.Key("padding");
      writer.Double(style.padding);
      writer.Key("gap");
      writer.Double(style.gap);
      writer.EndObject();
      writer.Key("children");
      writer.StartArray();
      for (const auto& child : node.children) {
        encode(*child);
      }
      writer.EndArray();
      writer.EndObject();
    };
    writer.StartObject();
    writer.Key("revision");
    writer.Uint64(impl_->state.revision());
    writer.Key("root");
    encode(*impl_->elements.root());
    writer.EndObject();
    return {buffer.GetString(), buffer.GetSize()};
  } catch (const Failure& failure) {
    return Error(failure.message);
  } catch (...) {
    return Error("internal tree render failure");
  }
}
#ifndef TEMPLATEX_NO_YOGA
std::string TemplateAssembler::Render(float width, TextMeasureCallback measure, void* context) {
  if (!impl_->synchronous_layout) {
    impl_->synchronous_layout = std::make_unique<RenderCache>();
  }
  return PrepareRender(width)(measure, context, *impl_->synchronous_layout);
}

std::string TemplateAssembler::RenderTyped(float width, TXTypedTextMeasurer measure,
                                           void* context) {
  if (!impl_->synchronous_layout) {
    impl_->synchronous_layout = std::make_unique<RenderCache>();
  }
  return PrepareRender(width, true, measure)(nullptr, context, *impl_->synchronous_layout);
}

TemplateAssembler::RenderTask TemplateAssembler::PrepareRender(float width, bool emit_snapshot) {
  return PrepareRender(width, emit_snapshot, nullptr);
}

TemplateAssembler::RenderTask TemplateAssembler::PrepareRender(float width, bool emit_snapshot,
                                                               TXTypedTextMeasurer typed) {
  if (!impl_->loaded) {
    return [](TextMeasureCallback, void*, RenderCache&) { return Error("no template loaded"); };
  }
  if (!std::isfinite(width) || width < 160 || width > 4096) {
    return [](TextMeasureCallback, void*, RenderCache&) {
      return Error("width must be in [160,4096]");
    };
  }
  auto mutations = TakeMutations();
  auto revision = impl_->state.revision();
  impl_->elements.ClearDirty();
  return
      [mutations = std::move(mutations), revision, width, emit_snapshot, typed, consumed = false](
          TextMeasureCallback measure, void* context, RenderCache& layout) mutable -> std::string {
        if (consumed) {
          return Error("render task already consumed");
        }
        consumed = true;
        try {
          auto status = layout.Apply(mutations);
          if (!status.ok()) {
            return Error(status.message());
          }
          mutations.clear();
          return layout.Render(width, measure, context, revision, emit_snapshot, typed);
        } catch (...) {
          return Error("internal render failure");
        }
      };
}
#endif

}  // namespace templatex
