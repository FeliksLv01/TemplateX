#ifndef TEMPLATEX_CORE_RENDERER_DOM_ELEMENT_H_
#define TEMPLATEX_CORE_RENDERER_DOM_ELEMENT_H_

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "core/base/status.h"
#include "core/component/component_node.h"
#include "core/component/property_catalog.h"
#include "core/value/value.h"

namespace templatex {

using NodeHandle = uint32_t;

// Empty payloads share a read-only default. Copies detach only on write.
template <class T>
class ColdPayload {
 public:
  bool HasValue() const { return bool(data_); }

  const T& Get() const {
    static const T defaults{};
    return data_ ? *data_ : defaults;
  }

  T& Write() {
    if (!data_) {
      data_ = std::make_shared<T>();
    } else if (data_.use_count() != 1) {
      data_ = std::make_shared<T>(*data_);
    }
    return *data_;
  }

  bool operator==(const ColdPayload& other) const {
    return data_ == other.data_ || Get() == other.Get();
  }

 private:
  std::shared_ptr<T> data_;
};

// Component strings retain their diagnostics field names. Defaults share storage across nodes.
class ComponentString {
 public:
  ComponentString() = default;

  template <const std::string& persistent>
  static ComponentString Default() {
    ComponentString result;
    result.text_ = std::shared_ptr<const std::string>(std::shared_ptr<void>{}, &persistent);
    return result;
  }

  ComponentString& operator=(std::string text) {
    if (text.empty()) {
      text_.reset();
    } else {
      text_ = std::make_shared<const std::string>(std::move(text));
    }
    return *this;
  }

  operator const std::string&() const {
    static const std::string empty;
    return text_ ? *text_ : empty;
  }

  operator std::string_view() const { return std::string_view(data(), size()); }

  bool empty() const { return size() == 0; }

  size_t size() const { return text_ ? text_->size() : 0; }

  const char* data() const { return text_ ? text_->data() : ""; }

  bool operator==(const ComponentString& other) const {
    return text_ == other.text_ || std::string_view(*this) == std::string_view(other);
  }

  bool operator==(std::string_view other) const { return std::string_view(*this) == other; }

 private:
  std::shared_ptr<const std::string> text_;
};

struct BorderData {
  std::optional<Value> border_radius;
  std::optional<Value> box_shadow;
  std::array<std::optional<Value>, 4> corner_radius;
  std::optional<Value> border_width;
  std::optional<Value> border_color;
  std::optional<Value> border_style;
  std::array<std::optional<Value>, 4> side_border_width;
  std::array<std::optional<Value>, 4> side_border_color;
  std::array<std::optional<Value>, 4> side_border_style;
  std::optional<BorderShorthand> border_shorthand;
  std::array<std::optional<BorderShorthand>, 4> side_border_shorthand;
  bool operator==(const BorderData&) const = default;
};

// Mutation batches and layout records can retain an immutable metadata snapshot.
class ListItems {
 public:
  const Value& Snapshot() const {
    static const Value empty(Value::Array{});
    return items_.HasValue() ? items_.Get() : empty;
  }

  void Assign(const std::optional<Value>& array) {
    if (array) {
      items_.Write() = *array;
    } else {
      items_ = {};
    }
  }

  Value::Array& Write() {
    if (!items_.HasValue()) {
      items_.Write() = Value(Value::Array{});
    }
    return items_.Write().MutableContainer<Value::Array>();
  }

  const Value::Array& Get() const { return std::get<Value::Array>(Snapshot().storage()); }

  bool HasValue() const { return items_.HasValue(); }

  bool operator==(const ListItems& other) const { return Snapshot() == other.Snapshot(); }

  size_t size() const { return Get().size(); }

  bool empty() const { return Get().empty(); }

  const Value& operator[](size_t i) const { return Get()[i]; }

 private:
  ColdPayload<Value> items_;
};

struct ControlData {
  double thickness = 1;
  std::string axis = "horizontal";
  std::string divider_color = "#E5E5E5";
  std::optional<float> width, height;
  double value = 0, min = 0, max = 100;
  std::optional<double> step;
  std::string on_color, off_color, thumb_color, active_track_color, inactive_track_color;
  std::string change_end_action;
  int selected_index = 0;
  double tab_bar_height = 44;
  std::string titles;
  std::string indicator_color = "#FF2442";
  std::string active_text_color = "#1F2329";
  std::string inactive_text_color = "#8F959E";
  bool operator==(const ControlData&) const = default;
};

// Custom properties and built-in control state are mutually exclusive.
struct CustomProps {
  ColdPayload<std::variant<Value::Object, ControlData>> storage;
  template <class T>
  const T& ReadAs() const {
    static const T defaults{};
    const auto* value = std::get_if<T>(&storage.Get());
    return value ? *value : defaults;
  }
  template <class T>
  T& WriteAs() {
    auto& data = storage.Write();
    if (!std::holds_alternative<T>(data)) {
      data.emplace<T>();
    }
    return std::get<T>(data);
  }
  bool HasValue() const { return storage.HasValue(); }
  const Value::Object& Get() const { return ReadAs<Value::Object>(); }
  Value::Object& Write() { return WriteAs<Value::Object>(); }
  bool operator==(const CustomProps&) const = default;

  const Value& at(const std::string& key) const { return Get().at(key); }

  bool contains(const std::string& key) const { return Get().contains(key); }

  void emplace(std::string key, Value value) { Write().emplace(std::move(key), std::move(value)); }
};

// Resolved values owned by a node, never pointers into the input JSON.
struct ElementData {
  inline static const std::string kOrientation = "vertical";
  inline static const std::string kDisabledFill = "#F2F2F2";
  inline static const std::string kCheckmark = "#FFFFFF";
  inline static const std::string kUncheckedColor = "#CCCCCC";
  inline static const std::string kCheckedColor = "#3077F1";
  inline static const std::string kShape = "circle";
  inline static const std::string kFit = "fill";
  ComponentType type = ComponentType::kView;
  LayoutStyle layout;
  std::string text;
  std::string action;
  ComponentString long_press_action;
  ComponentString load_action;
  ComponentString error_action;
  ComponentString url;
  ComponentString description;
  ComponentString fit = ComponentString::Default<kFit>();
  ComponentString placeholder;
  std::string background_color;
  std::string color;
  std::string text_align = "left";
  std::string overflow = "hidden";
  double opacity = 1;
  ColdPayload<BorderData> border;
  bool checked = false;
  bool indeterminate = false;
  ComponentString shape = ComponentString::Default<kShape>();
  ComponentString change_action;
  ComponentString checked_color = ComponentString::Default<kCheckedColor>();
  ComponentString unchecked_border_color = ComponentString::Default<kUncheckedColor>();
  ComponentString checkmark_color = ComponentString::Default<kCheckmark>();
  ComponentString disabled_fill_color = ComponentString::Default<kDisabledFill>();
  ComponentString value;
  ComponentString input_action;
  bool read_only = false;
  bool disabled = false;
  bool virtual_list = false;
  ComponentString list_orientation = ComponentString::Default<kOrientation>();
  bool scroll_bar_enable = true;
  int span_count = 1;
  ListItems list_items;
  // List metadata and RichText runs are mutually exclusive and share one cold slot.
  const ListItems& RichSpans() const { return list_items; }
  ListItems& RichSpans() { return list_items; }
  float font_size = 15;
  float line_height = 0;
  float letter_spacing = 0;
  int font_weight = 400;
  int max_lines = 0;
  ComponentString custom_type;
  CustomProps custom_props;
  const ControlData& Controls() const { return custom_props.ReadAs<ControlData>(); }
  ControlData& MutableControls() { return custom_props.WriteAs<ControlData>(); }
  void ResolveDividerSize();
  bool operator==(const ElementData&) const = default;
  using PropertyVisitor = std::function<void(std::string_view, std::optional<Value>)>;
  void VisitPropertyChanges(PropertyDomain domain, const ElementData* old,
                            const PropertyVisitor& visit) const;
  Value::Object Props() const;
  Value::Object Style() const;
  Value::Object BorderStyles() const;
  Status ApplyProperty(PropertyDomain domain, std::string_view name,
                       const std::optional<Value>& value);
  void RecalculateBorder();
};

// Engine-thread object. Children retain their nodes; the parent is non-owning.
// ElementManager coordinates replacement/moves so retained nodes keep identity.
struct Element final : ElementData {
  ~Element();
  NodeHandle handle = 0;
  std::string id;
  Element* parent = nullptr;
  std::vector<std::shared_ptr<Element>> children;

  std::shared_ptr<Element> Clone() const;

  // Only validated resolved values enter here. Equal normalized values do not
  // dirty the node; property scope comes from the existing component catalog.
  void UpdateResolvedData(ElementData data);
  void MarkDirty(UpdateScope scope);
  bool IsDirty(UpdateScope scope) const;

  bool NeedsLayout() const { return subtree_needs_layout_; }

  void ClearDirty();

 private:
  uint8_t dirty_ = static_cast<uint8_t>(UpdateScope::kStructure);
  bool subtree_needs_layout_ = true;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_DOM_ELEMENT_H_
