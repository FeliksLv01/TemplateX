#include "core/document/card.h"
#include <atomic>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <vector>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include "core/expression/expression_engine.h"
#include "core/public/templatex_engine.h"

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using J = json::Value;
using Allocator = json::Document::AllocatorType;
using Cache = std::map<std::string, std::shared_ptr<const CompiledExpression>>;
struct Failure { std::string message; };
[[noreturn]] void Fail(std::string message) { throw Failure{std::move(message)}; }
std::string String(const J& v) { return {v.GetString(), v.GetStringLength()}; }
const J* Field(const J& v, const char* key) {
  if (!v.IsObject()) return nullptr;
  auto i = v.FindMember(key); return i == v.MemberEnd() ? nullptr : &i->value;
}
std::string Text(const J& v, const char* key) { auto p = Field(v, key); return p && p->IsString() ? String(*p) : std::string(); }
std::string Encode(const J& v) { json::StringBuffer b; json::Writer<json::StringBuffer> w(b); v.Accept(w); return {b.GetString(), b.GetSize()}; }
std::string Error(const std::string& message) {
  json::Document d; d.SetObject(); d.AddMember("error", J(message.c_str(), d.GetAllocator()), d.GetAllocator()); return Encode(d);
}
void Validate(const J& v, size_t& count, size_t depth = 0) {
  if (++count > 10000 || depth > 32) Fail("JSON budget exceeded");
  if (v.IsNumber() && (!std::isfinite(v.GetDouble()) || (std::trunc(v.GetDouble()) == v.GetDouble() && std::abs(v.GetDouble()) > 9007199254740991.0))) Fail("invalid or unsafe number");
  if (v.IsArray()) for (auto& x : v.GetArray()) Validate(x, count, depth + 1);
  if (v.IsObject()) { std::set<std::string> keys; for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
    if (!keys.insert(String(i->name)).second) Fail("duplicate JSON key"); Validate(i->value, count, depth + 1);
  }}
}
json::Document Parse(std::string_view input) {
  if (input.size() > 1024 * 1024) Fail("JSON exceeds 1 MiB");
  json::Document d; d.Parse<json::kParseValidateEncodingFlag | json::kParseIterativeFlag | json::kParseFullPrecisionFlag>(input.data(), input.size());
  if (d.HasParseError()) Fail("invalid JSON"); size_t count = 0; Validate(d, count); return d;
}
Value Convert(const J& v) {
  if (v.IsNull()) return {}; if (v.IsBool()) return Value(v.GetBool()); if (v.IsNumber()) return Value(v.GetDouble()); if (v.IsString()) return Value(String(v));
  if (v.IsArray()) { Value::Array a; for (auto& x : v.GetArray()) a.push_back(Convert(x)); return Value(std::move(a)); }
  Value::Object o; for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) o.emplace(String(i->name), Convert(i->value)); return Value(std::move(o));
}
J ToJson(const Value& v, Allocator& a) {
  if (v.is_null()) return J(); if (auto p = std::get_if<bool>(&v.storage())) return J(*p); if (auto p = std::get_if<double>(&v.storage())) return J(*p);
  if (auto p = std::get_if<std::string>(&v.storage())) return J(p->data(), static_cast<json::SizeType>(p->size()), a);
  if (auto p = std::get_if<Value::Array>(&v.storage())) { J out(json::kArrayType); for (auto& x : *p) out.PushBack(ToJson(x, a), a); return out; }
  J out(json::kObjectType); for (auto& [k, x] : std::get<Value::Object>(v.storage())) out.AddMember(J(k.data(), static_cast<json::SizeType>(k.size()), a), ToJson(x, a), a); return out;
}
std::string Source(const J& v) {
  if (!v.IsString()) return {}; auto s = String(v); if (!s.starts_with("${")) return {};
  if (!s.ends_with("}") || s.size() <= 3) Fail("expression must occupy the entire value"); return s.substr(2, s.size() - 3);
}
void CompileValues(const J& v, Cache& cache) {
  auto source = Source(v);
  if (!source.empty() && !cache.contains(source)) {
    if (cache.size() >= 256) Fail("expression cache budget exceeded");
    std::shared_ptr<const CompiledExpression> compiled; auto status = CompiledExpression::Compile(source, &compiled);
    if (!status.ok()) Fail(status.message()); cache.emplace(source, std::move(compiled));
  }
  if (v.IsArray()) for (auto& x : v.GetArray()) CompileValues(x, cache);
  if (v.IsObject()) for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) CompileValues(i->value, cache);
}
Value Evaluate(const J& v, const Value& context, const Cache& cache, size_t depth = 0) {
  if (depth > 32) Fail("binding depth exceeded"); auto source = Source(v);
  if (!source.empty()) {
    auto i = cache.find(source); if (i == cache.end()) Fail("expression not compiled");
    ExpressionResult result; auto status = i->second->Evaluate(context, &result); if (!status.ok()) Fail(status.message());
    return result.value; // Evaluated strings/objects are data, never executed again.
  }
  if (v.IsString()) { auto s = String(v); if (s.starts_with("$${") && s.ends_with("}")) s.erase(0, 1); return Value(std::move(s)); }
  if (v.IsArray()) { Value::Array a; for (auto& x : v.GetArray()) a.push_back(Evaluate(x, context, cache, depth + 1)); return Value(std::move(a)); }
  if (v.IsObject()) { Value::Object o; for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) o.emplace(String(i->name), Evaluate(i->value, context, cache, depth + 1)); return Value(std::move(o)); }
  return Convert(v);
}
void Keys(const J& v, std::initializer_list<std::string_view> allowed) {
  if (!v.IsObject()) Fail("expected object");
  for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) { auto name = String(i->name); bool found = false; for (auto key : allowed) found |= name == key; if (!found) Fail("unsupported field: " + name); }
}
struct Entry { std::string id, type, text, action; bool disabled = false;
  float font_size = 15; int font_weight = 400; int max_lines = 0; float padding = 0;
};
struct EventBinding { const J* params; Value item; size_t index; bool has_item; };
struct Snapshot {
  ComponentNode root; std::vector<Entry> entries; std::map<std::string, EventBinding> events;
  std::map<std::string, std::string> handles; std::set<std::string> ids;
};
std::atomic<uint64_t> next_instance{0};
}
struct Card::Impl {
  json::Document definition, data; Cache cache; Snapshot current;
  uint64_t revision = 0, instance = ++next_instance, sequence = 0; bool loaded = false;
  Value Context(const Value& state, const Value* item, size_t index, const Value* event = nullptr) {
    Value::Object context{{"data", state}};
    if (item) { context.emplace("item", *item); context.emplace("index", Value(static_cast<double>(index))); }
    if (event) context.emplace("event", *event); return Value(std::move(context));
  }
  ComponentNode Build(const J& def, const Value& state, const Cache& expressions, Snapshot& out,
                      const std::map<std::string, std::string>& previous, const Value* item = nullptr,
                      size_t index = 0, std::string prefix = {}, size_t depth = 0) {
    if (depth > 32 || out.entries.size() >= 1000) Fail("template node budget exceeded");
    Keys(def, {"id", "type", "props", "style", "events", "children", "template"});
    auto local = Text(def, "id"); if (local.empty() || local.find('/') != std::string::npos) Fail("node id must be nonempty and contain no slash");
    ComponentNode node; node.id = prefix + local; node.type = Text(def, "type");
    if (!out.ids.insert(node.id).second) Fail("duplicate node id");
    bool text = node.type == "Text", button = node.type == "Button", list = node.type == "List";
    if (!text && !button && !list && node.type != "View" && node.type != "Column" && node.type != "Row") Fail("unsupported component: " + node.type);
    const Value context = Context(state, item, index); Entry entry{node.id, node.type, {}, {}};
    auto props = Field(def, "props");
    if (props) {
      if (text) Keys(*props, {"text"}); else if (button) Keys(*props, {"text", "disabled"}); else if (list) Keys(*props, {"items"}); else Keys(*props, {});
      if (auto t = Field(*props, "text")) { auto value = Evaluate(*t, context, expressions); auto s = std::get_if<std::string>(&value.storage()); if (!s) Fail(node.id + ".props.text must evaluate to string"); entry.text = *s; }
      if (auto d = Field(*props, "disabled")) { auto value = Evaluate(*d, context, expressions); auto b = std::get_if<bool>(&value.storage()); if (!b) Fail(node.id + ".props.disabled must evaluate to bool"); entry.disabled = *b; }
    }
    if ((text || button) && (!props || !Field(*props, "text"))) Fail(node.id + ".props.text is required");
    node.layout.flex_shrink = 0; node.layout.flex_direction = node.type == "Row" ? FlexDirection::kRow : FlexDirection::kColumn;
    if (button) node.layout.height = 44;
    if (auto style = Field(def, "style")) {
      Keys(*style, {"height", "width", "gap", "padding", "flexGrow", "fontSize", "fontWeight", "maxLines"});
      for (auto i = style->MemberBegin(); i != style->MemberEnd(); ++i) {
        auto value = Evaluate(i->value, context, expressions); auto n = std::get_if<double>(&value.storage());
        if (!n || !std::isfinite(*n) || *n < 0 || *n > 10000) Fail(node.id + ".style." + String(i->name) + " must be number in [0,10000]");
        auto name = String(i->name); float v = static_cast<float>(*n);
        if (name == "fontSize" || name == "fontWeight" || name == "maxLines") {
          if (!text && !button) Fail("text styles require Text or Button");
          if (name == "fontSize") { if (v < 1 || v > 256) Fail("fontSize must be in [1,256]"); entry.font_size = v; }
          else if (name == "fontWeight") { if (v != 400 && v != 700) Fail("fontWeight supports 400/700"); entry.font_weight = static_cast<int>(v); }
          else { if (v != std::floor(v) || v > 100) Fail("maxLines must be integer in [0,100]"); entry.max_lines = static_cast<int>(v); }
          continue;
        }
        if (name == "height") node.layout.height = v; else if (name == "width") node.layout.width = v; else if (name == "gap") node.layout.gap = v; else if (name == "padding") node.layout.padding = v; else node.layout.flex_grow = v;
      }
    }
    if (auto events = Field(def, "events")) {
      if (!button) Fail("only Button supports press in demo"); Keys(*events, {"press"});
      if (auto press = Field(*events, "press")) {
        Keys(*press, {"action", "params"}); auto params = Field(*press, "params");
        if (Text(*press, "action") != "set" || !params) Fail("demo press requires set action and params");
        auto old = previous.find(node.id); entry.action = old == previous.end() ? std::to_string(instance) + ":" + std::to_string(++sequence) : old->second;
        out.handles.emplace(node.id, entry.action);
        if (!entry.disabled) out.events.emplace(entry.action, EventBinding{params, item ? *item : Value(), index, item != nullptr});
      }
    }
    entry.padding = node.layout.padding;
    out.entries.push_back(entry);
    if (list) {
      auto items = props ? Field(*props, "items") : nullptr; auto model = Field(def, "template");
      if (!items || !model || Field(def, "children")) Fail("List requires props.items and template, no children");
      auto value = Evaluate(*items, context, expressions); auto array = std::get_if<Value::Array>(&value.storage());
      if (!array || array->size() > 100) Fail("List items must evaluate to array (max 100)");
      for (size_t i = 0; i < array->size(); ++i) {
        auto& row = (*array)[i]; auto obj = std::get_if<Value::Object>(&row.storage()); if (!obj) Fail("list item must be object");
        auto key = obj->find("id"); auto id = key == obj->end() ? nullptr : std::get_if<std::string>(&key->second.storage());
        if (!id || id->empty() || id->find('/') != std::string::npos) Fail("item id must be nonempty string without slash");
        node.children.push_back(Build(*model, state, expressions, out, previous, &row, i, node.id + "/" + *id + "/", depth + 1));
      }
    } else {
      if (Field(def, "template")) Fail("template is only supported on List");
      if (auto children = Field(def, "children")) { if (!children->IsArray() || text || button) Fail("invalid children");
        for (auto& child : children->GetArray()) node.children.push_back(Build(child, state, expressions, out, previous, item, index, prefix, depth + 1));
      }
    }
    return node;
  }
  Snapshot BuildDocument(const J& def, const J& state, const Cache& expressions, bool preserve) {
    Keys(def, {"root"}); if (!state.IsObject() || !Field(def, "root")) Fail("template.root and object data required");
    Snapshot result; const std::map<std::string, std::string> empty;
    result.root = Build(def["root"], Convert(state), expressions, result, preserve ? current.handles : empty); return result;
  }
  void Patch(const J& patch) {
    if (!loaded || !patch.IsObject()) Fail("data patch must be object on loaded card");
    json::Document next; next.CopyFrom(data, next.GetAllocator());
    for (auto i = patch.MemberBegin(); i != patch.MemberEnd(); ++i) { next.RemoveMember(i->name); next.AddMember(J(i->name, next.GetAllocator()), J(i->value, next.GetAllocator()), next.GetAllocator()); }
    size_t count = 0; Validate(next, count); auto snapshot = BuildDocument(definition, next, cache, true);
    data.Swap(next); current = std::move(snapshot); ++revision;
  }
};
Card::Card() : impl_(std::make_unique<Impl>()) {}
Card::~Card() = default;
std::string Card::Load(std::string_view input) {
  try {
    auto envelope = Parse(input); Keys(envelope, {"template", "data"}); auto def = Field(envelope, "template"), data = Field(envelope, "data");
    if (!def || !data) Fail("load requires separate template and data");
    json::Document next; next.CopyFrom(*def, next.GetAllocator()); Cache cache; CompileValues(next, cache);
    auto snapshot = impl_->BuildDocument(next, *data, cache, false); json::Document state; state.CopyFrom(*data, state.GetAllocator());
    impl_->definition.Swap(next); impl_->data.Swap(state); impl_->cache = std::move(cache); impl_->current = std::move(snapshot); impl_->loaded = true; ++impl_->revision; return "{}";
  } catch (const Failure& f) { return Error(f.message); } catch (...) { return Error("internal load failure"); }
}
std::string Card::UpdateData(std::string_view input) {
  try { auto patch = Parse(input); impl_->Patch(patch); return "{}"; } catch (const Failure& f) { return Error(f.message); } catch (...) { return Error("internal update failure"); }
}
std::string Card::Dispatch(std::string_view handle, std::string_view payload) {
  try {
    if (!impl_->loaded) Fail("no template loaded"); auto i = impl_->current.events.find(std::string(handle));
    if (i == impl_->current.events.end()) Fail("stale, disabled or unknown event handle");
    auto event_payload = Parse(payload); if (!event_payload.IsObject()) Fail("event payload must be object");
    Value event(Value::Object{{"type", Value(std::string("press"))}, {"payload", Convert(event_payload)}}); const auto& binding = i->second;
    auto context = impl_->Context(Convert(impl_->data), binding.has_item ? &binding.item : nullptr, binding.index, &event);
    // All params read one pre-action snapshot; commit only after complete evaluation and validation.
    auto result = Evaluate(*binding.params, context, impl_->cache); json::Document patch;
    auto value = ToJson(result, patch.GetAllocator()); patch.CopyFrom(value, patch.GetAllocator());
    impl_->Patch(patch); return "{}";
  } catch (const Failure& f) { return Error(f.message); } catch (...) { return Error("internal dispatch failure"); }
}
std::string Card::Render(float width, TextMeasureCallback measure, void* context) {
  return PrepareRender(width)(measure, context);
}
Card::RenderTask Card::PrepareRender(float width) {
  if (!impl_->loaded) return [](TextMeasureCallback, void*) { return Error("no template loaded"); };
  auto entries = impl_->current.entries;
  auto root = impl_->current.root;
  auto revision = impl_->revision;
  return [entries = std::move(entries), source = std::move(root), revision, width](TextMeasureCallback measure, void* context) -> std::string {
  try {
    auto root = source;
    if (!std::isfinite(width) || width < 160 || width > 4096) Fail("width must be in [160,4096]");
    root.layout.width = width; LayoutResult layout;
    size_t entry_index = 0;
    std::function<void(ComponentNode&)> prepare = [&](ComponentNode& node) {
      const auto& entry = entries[entry_index++];
      if (entry.type == "Text") {
        if (!measure && !node.layout.height) Fail("auto-height Text requires platform text measurer");
        if (measure) {
          json::StringBuffer buffer; json::Writer<json::StringBuffer> writer(buffer);
          writer.StartObject(); writer.Key("text"); writer.String(entry.text.data(), entry.text.size());
          writer.Key("fontSize"); writer.Double(entry.font_size); writer.Key("fontWeight"); writer.Int(entry.font_weight);
          writer.Key("maxLines"); writer.Int(entry.max_lines); writer.EndObject();
          std::string request(buffer.GetString(), buffer.GetSize());
          node.measure = [measure, context, request](float w, MeasureMode wm, float h, MeasureMode hm) {
            MeasuredSize size{NAN, NAN};
            measure(context, request.c_str(), w, static_cast<int>(wm), h, static_cast<int>(hm), &size.width, &size.height);
            return size;
          };
        }
      }
      for (auto& child : node.children) prepare(child);
    };
    prepare(root);
    auto status = Engine::Create()->Layout(root, {width, std::numeric_limits<float>::quiet_NaN()}, &layout); if (!status.ok()) Fail(status.message());
    json::StringBuffer b; json::Writer<json::StringBuffer> w(b); w.StartObject(); w.Key("revision"); w.Uint64(revision);
    w.Key("height"); w.Double(layout.frames.front().frame.height); w.Key("nodes"); w.StartArray();
    for (size_t i = 0; i < layout.frames.size(); ++i) { auto& e = entries[i]; auto& f = layout.frames[i].frame;
      w.StartObject(); w.Key("id"); w.String(e.id.data(), e.id.size()); w.Key("type"); w.String(e.type.c_str());
      w.Key("text"); w.String(e.text.data(), e.text.size()); w.Key("action"); w.String(e.action.c_str()); w.Key("disabled"); w.Bool(e.disabled);
      w.Key("fontSize"); w.Double(e.font_size); w.Key("fontWeight"); w.Int(e.font_weight); w.Key("maxLines"); w.Int(e.max_lines);
      w.Key("padding"); w.Double(e.padding);
      w.Key("x"); w.Double(f.x); w.Key("y"); w.Double(f.y); w.Key("width"); w.Double(f.width); w.Key("height"); w.Double(f.height); w.EndObject();
    }
    w.EndArray(); w.EndObject(); return {b.GetString(), b.GetSize()};
  } catch (const Failure& f) { return Error(f.message); } catch (...) { return Error("internal render failure"); }
  };
}
}
