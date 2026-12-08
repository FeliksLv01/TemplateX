#include "core/binary/binary_template.h"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <limits>
#include <set>

#include <rapidjson/encodings.h>
#include <rapidjson/memorystream.h>

#include "core/base/binary_io.h"
#include "core/base/parse_utils.h"
#include "core/binary/decoded_template.h"
#include "core/component/property_catalog.h"
#include "core/value/json_value.h"

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using J = json::Value;
using wire::Reader;
using wire::Require;
using wire::Writer;

enum class Section : uint8_t {
  Strings = 1,
  Nodes,
  StaticProps,
  Bindings,
  Exprs,
  Events,
  Components,
  Symbols,
  Constants,
  Defaults
};

enum class Tag : uint8_t {
  Null,
  Boolean,
  Number,
  String,
  Compound,
  Expression,
  Array,
  Object,
  Integer,
  Float,
  Rgb,
  Rgba,
  RgbUpper,
  RgbaUpper
};

constexpr size_t Index(Section section) { return static_cast<size_t>(section); }

constexpr uint32_t kNone = UINT32_MAX;
constexpr size_t kMaxBytes = 4 * kMaxJsonBytes;
constexpr uint16_t kSymbolBase = 0x8000;

std::string_view Text(const J& j) {
  Require(j.IsString(), "expected template string");
  return JsonStringView(j);
}

J Str(std::string_view s) { return J(json::StringRef(s.data(), s.size())); }

J Default(unsigned domain, std::string_view key) {
#include "binary_defaults.inc"
  return J();
}

void CheckNumber(double value) { Require(IsSafeNumber(value), "unsafe template number"); }

void CheckObject(const J& v) { Require(v.IsObject(), "expected template object"); }

void Fields(const J& v, std::initializer_list<std::string_view> allowed) {
  CheckObject(v);
  for (auto& m : v.GetObject()) {
    Require(std::find(allowed.begin(), allowed.end(), Text(m.name)) != allowed.end(),
            "unknown template field");
  }
}

void CheckInput(const J& v, size_t& count, size_t depth) {
  Require(++count <= 10000 && depth <= 32, "template budget exceeded");
  if (v.IsObject()) {
    std::set<std::string_view> names;
    for (auto& m : v.GetObject()) {
      Require(names.insert(Text(m.name)).second, "duplicate template key");
      CheckInput(m.value, count, depth + 1);
    }
  } else if (v.IsArray()) {
    for (auto& e : v.GetArray()) {
      CheckInput(e, count, depth + 1);
    }
  } else if (v.IsNumber()) {
    CheckNumber(v.GetDouble());
  }
}

bool Dynamic(const J& value) {
  if (value.IsString()) {
    return Text(value).starts_with("${");
  }
  if (value.IsArray()) {
    return std::any_of(value.Begin(), value.End(), Dynamic);
  }
  if (value.IsObject()) {
    return std::any_of(value.MemberBegin(), value.MemberEnd(),
                       [](const auto& field) { return Dynamic(field.value); });
  }
  return false;
}

struct Encoder {
  std::array<Writer, Index(Section::Defaults) + 1> sections;
  std::map<std::string_view, uint32_t> strings;
  std::map<std::string_view, uint32_t> expressions;
  std::map<std::string_view, uint32_t> symbols;
  std::vector<std::string_view> pool;
  uint32_t node_count = 0;
  Writer node_names;

  uint32_t Intern(std::string_view s) {
    auto [it, added] = strings.emplace(s, pool.size());
    if (added) {
      pool.push_back(s);
    }
    return it->second;
  }

  uint32_t Expr(std::string_view s) {
    auto [it, added] = expressions.emplace(s, expressions.size());
    if (added) {
      Require(s.ends_with("}") && s.size() > 3 && expressions.size() <= 256,
              "invalid expression or expression count");
      std::shared_ptr<const CompiledExpression> expr;
      auto status = CompiledExpression::Compile(s.substr(2, s.size() - 3), &expr);
      if (!status.ok()) {
        throw std::invalid_argument(status.message());
      }
      sections[Index(Section::Exprs)].Text(expr->Serialize());
    }
    return it->second;
  }

  std::optional<std::pair<Tag, uint64_t>> Color(std::string_view text) {
    if (!IsValidHexColor(text)) {
      return {};
    }
    const bool upper = text.find_first_of("ABCDEF") != text.npos;
    if (upper && text.find_first_of("abcdef") != text.npos) {
      return {};
    }
    uint32_t value = 0;
    auto end = text.data() + text.size();
    auto parsed = std::from_chars(text.data() + 1, end, value, 16);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
      return {};
    }
    if (text.size() == 7) {
      return std::pair{upper ? Tag::RgbUpper : Tag::Rgb, (value << 8) | 255u};
    }
    return std::pair{upper ? Tag::RgbaUpper : Tag::Rgba, value};
  }

  std::pair<Tag, uint64_t> Scalar(const J& v, bool color = false) {
    if (v.IsNull()) {
      return {Tag::Null, 0};
    }
    if (v.IsBool()) {
      return {Tag::Boolean, v.GetBool()};
    }
    if (v.IsString()) {
      auto s = Text(v);
      if (s.starts_with("${")) {
        return {Tag::Expression, Expr(s)};
      }
      if (color) {
        if (auto rgba = Color(s)) {
          return *rgba;
        }
      }
      return {Tag::String, Intern(s)};
    }
    if (v.IsInt()) {
      return {Tag::Integer, std::bit_cast<uint32_t>(v.GetInt())};
    }
    double number = v.GetDouble();
    if (std::abs(number) <= std::numeric_limits<float>::max() &&
        static_cast<float>(number) == number) {
      return {Tag::Float, std::bit_cast<uint32_t>(static_cast<float>(number))};
    }
    return {Tag::Number, std::bit_cast<uint64_t>(v.GetDouble())};
  }

  void Value(Writer& w, const J& v) {
    if (v.IsObject() || v.IsArray()) {
      w.Put(static_cast<uint8_t>(v.IsObject() ? Tag::Object : Tag::Array), 1);
      w.Var(v.IsObject() ? v.MemberCount() : v.Size());
      if (v.IsObject()) {
        for (auto& m : v.GetObject()) {
          w.Var(Intern(Text(m.name)));
          Value(w, m.value);
        }
      } else {
        for (auto& child : v.GetArray()) {
          Value(w, child);
        }
      }
    } else {
      auto [tag, payload] = Scalar(v);
      w.Put(static_cast<uint8_t>(tag), 1);
      if (tag == Tag::Number || tag == Tag::Float) {
        w.Put(payload, tag == Tag::Number ? 8 : 4);
      } else {
        w.Var(payload);
      }
    }
  }

  uint32_t Constant(const J& v) {
    auto& w = sections[Index(Section::Constants)];
    auto offset = w.bytes.size();
    Value(w, v);
    return offset;
  }

  uint16_t Property(ComponentType type, unsigned domain, std::string_view key) {
    if (auto prop = FindProperty(type, static_cast<PropertyDomain>(domain), key)) {
      return static_cast<uint16_t>(prop->id);
    }
    Require(type == ComponentType::kCustom, "unknown built-in component property");
    auto [it, added] = symbols.emplace(key, symbols.size());
    Require(it->second < kSymbolBase, "too many custom properties");
    if (added) {
      sections[Index(Section::Symbols)].Put(Intern(key), 4);
    }
    return kSymbolBase + it->second;
  }

  void Properties(uint32_t node, ComponentType type, unsigned domain, const J& props) {
    CheckObject(props);
    for (auto& m : props.GetObject()) {
      auto key = Text(m.name);
      auto id = Property(type, domain, key);
      const auto* property = PropertyById(id);
      if (property && !Dynamic(m.value)) {
        std::string error;
        if (!ValidateProperty(*property, ValueFromJson(m.value), &error)) {
          throw std::invalid_argument(std::string(key) + " " + error);
        }
      }
      auto d = Default(domain, key);
      if (!d.IsNull() && m.value == d) {
        // Presence is observable (required text, Card padding and explicit style).
        auto& w = sections[Index(Section::Defaults)];
        w.Var(node);
        w.Put(domain, 1);
        w.Var(id);
        continue;
      }
      auto [tag, payload] =
          (m.value.IsArray() || m.value.IsObject())
              ? std::pair<Tag, uint64_t>{Tag::Compound, Constant(m.value)}
              : Scalar(m.value, property && property->type == PropertyValueType::kColor);
      auto& w = sections[Index(tag == Tag::Expression ? Section::Bindings : Section::StaticProps)];
      w.Put(id, 2);
      w.Put(domain, 1);
      w.Put(tag == Tag::Expression ? 0 : static_cast<uint8_t>(tag), 1);
      w.Put(payload, tag == Tag::Expression ? 4 : 8);
    }
  }

  void Event(std::string_view name, const J& obj, bool capture) {
    Fields(obj, {"action", "params", "actions", "capture", "stopPropagation"});
    bool chain = obj.HasMember("actions");
    Require(!chain ||
                (obj["actions"].IsArray() && !obj.HasMember("params") && !obj.HasMember("action")),
            "invalid action chain");
    Require(chain || obj.HasMember("action") || (!capture && obj.HasMember("capture")),
            "event requires target or capture action");
    auto& w = sections[Index(Section::Events)];
    w.Put(Intern(name), 4);
    w.Put(obj.HasMember("action") ? Intern(Text(obj["action"])) : kNone, 4);
    w.Put(chain                     ? Constant(obj["actions"])
          : obj.HasMember("params") ? Constant(obj["params"])
                                    : kNone,
          4);
    w.Put(chain ? 2 : obj.HasMember("params"), 2);
    unsigned flags = capture;
    if (obj.HasMember("stopPropagation")) {
      Require(obj["stopPropagation"].IsBool(), "invalid stopPropagation");
      flags |= obj["stopPropagation"].GetBool() ? 6 : 2;
    }
    w.Put(flags, 1);
    if (obj.HasMember("capture")) {
      Require(!capture, "nested capture");
      Event(name, obj["capture"], true);
    }
  }

  uint32_t Node(const J& n, uint32_t parent, uint16_t flags = 0, std::string_view cell_name = {}) {
    bool cell = (flags & 4) != 0;
    if (cell) {
      Fields(n, {"component", "props"});
    } else {
      Fields(n, {"id", "type", "props", "style", "events", "component", "children", "template",
                 "cells"});
    }
    Require(cell || (n.HasMember("type") && n.HasMember("id")), "node requires type and id");
    auto index = node_count++;
    auto type_name = cell ? std::string_view("Component") : Text(n["type"]);
    auto* builtin = FindComponent(type_name);
    auto type = builtin ? builtin->type : ComponentType::kCustom;
    auto& w = sections[Index(Section::Nodes)];
    w.Put(index, 4);
    node_names.Var(Intern(cell ? cell_name : Text(n["id"])));
    w.Put(parent, 4);
    w.Put(static_cast<unsigned>(type), 2);
    w.Put(builtin ? kNone : Intern(type_name), 4);
    if (n.HasMember("children")) {
      flags |= 2;
    }
    if (n.HasMember("cells")) {
      flags |= 8;
    }
    w.Put(flags, 2);
    auto props = sections[Index(Section::StaticProps)].bytes.size() / 12;
    auto bindings = sections[Index(Section::Bindings)].bytes.size() / 8;
    auto events = sections[Index(Section::Events)].bytes.size() / 15;
    if (n.HasMember("props")) {
      Properties(index, type, 0, n["props"]);
    }
    if (n.HasMember("style")) {
      Properties(index, type, 1, n["style"]);
    }
    if (n.HasMember("events")) {
      CheckObject(n["events"]);
      for (auto& e : n["events"].GetObject()) {
        Event(Text(e.name), e.value, false);
      }
    }
    for (auto [offset, end] :
         {std::pair{props, sections[Index(Section::StaticProps)].bytes.size() / 12},
          {bindings, sections[Index(Section::Bindings)].bytes.size() / 8},
          {events, sections[Index(Section::Events)].bytes.size() / 15}}) {
      w.Put(offset, 4);
      w.Put(end - offset, 2);
    }
    auto& entries = sections[Index(Section::Components)];
    if (n.HasMember("component")) {
      entries.Put(1, 1);
      entries.Var(index);
      entries.Var(Intern(Text(n["component"])));
    }
    if (n.HasMember("cells")) {
      CheckObject(n["cells"]);
      for (auto& entry : n["cells"].GetObject()) {
        entries.Put(2, 1);
        entries.Var(index);
        entries.Var(node_count);
        Node(entry.value, index, 4, Text(entry.name));
      }
    }
    if (n.HasMember("children")) {
      Require(n["children"].IsArray(), "expected children array");
      for (auto& child : n["children"].GetArray()) {
        Node(child, index);
      }
    }
    if (n.HasMember("template")) {
      Node(n["template"], index, 1);
    }
    return index;
  }

  std::string Encode(const J& def) {
    Fields(def, {"root", "components"});
    Require(def.HasMember("root"), "template requires root");
    sections[Index(Section::Nodes)].Put(0, 4);
    Node(def["root"], kNone);
    if (def.HasMember("components")) {
      CheckObject(def["components"]);
      for (auto& m : def["components"].GetObject()) {
        Fields(m.value, {"root", "props"});
        Require(m.value.HasMember("root"), "component requires root");
        auto& w = sections[Index(Section::Components)];
        w.Put(0, 1);
        w.Var(node_count);
        w.Var(Intern(Text(m.name)));
        w.Put(m.value.HasMember("props") ? Constant(m.value["props"]) : kNone, 4);
        Node(m.value["root"], kNone);
      }
    }
    sections[Index(Section::Components)].bytes.insert(0, node_names.bytes);
    Writer count;
    count.Put(node_count, 4);
    sections[Index(Section::Nodes)].bytes.replace(0, 4, count.bytes);
    auto& table = sections[Index(Section::Strings)];
    table.Put(pool.size(), 4);
    size_t offset = 0;
    for (auto s : pool) {
      table.Put(offset, 4);
      offset += s.size();
    }
    table.Put(offset, 4);
    for (auto s : pool) {
      table.bytes.append(s);
    }
    std::vector<unsigned> tags;
    size_t total = 17;
    for (unsigned i = 1; i < sections.size(); ++i) {
      if ((i != Index(Section::Events) && i != Index(Section::Symbols) &&
           i != Index(Section::Constants) && i != Index(Section::Defaults)) ||
          !sections[i].bytes.empty()) {
        tags.push_back(i);
        total += 9 + sections[i].bytes.size();
      }
    }
    Require(total <= kMaxBytes, "TXB exceeds byte limit");
    Writer out;
    out.bytes = "TXB1";
    out.Put(1, 2);
    out.Put(0, 2);
    out.Put(TX_CATALOG_HASH, 4);
    out.Put(total, 4);
    out.Put(tags.size(), 1);
    offset = 17 + 9 * tags.size();
    for (auto tag : tags) {
      auto size = sections[tag].bytes.size();
      out.Put(tag, 1);
      out.Put(offset, 4);
      out.Put(size, 4);
      offset += size;
    }
    for (auto tag : tags) {
      out.bytes += sections[tag].bytes;
    }
    return std::move(out.bytes);
  }
};

struct Decoder {
  std::array<std::string_view, Index(Section::Defaults) + 1> sections{};
  DecodedTemplate output;
  std::vector<std::string_view> strings;
  std::vector<std::string_view> symbols;
  std::vector<J> nodes;
  std::vector<uint32_t> parents;
  std::vector<uint16_t> flags;
  std::map<size_t, size_t> constant_ranges;
  size_t value_count = 0;
  size_t referenced_bytes = 0;

  auto& Alloc() { return output.definition.GetAllocator(); }

  void Add(J& obj, J key, J value) {
    Require(!obj.HasMember(key), "duplicate binary member");
    obj.AddMember(key, value, Alloc());
  }

  J& Group(J& obj, const char* key) {
    if (!obj.HasMember(key)) {
      obj.AddMember(J(json::StringRef(key)), J(json::kObjectType), Alloc());
    }
    return obj[key];
  }

  std::string_view Lookup(uint64_t i) {
    Require(i < strings.size(), "invalid string index");
    auto s = strings[i];
    referenced_bytes += s.size();
    Require(referenced_bytes <= 4 * kMaxJsonBytes, "binary string reference budget exceeded");
    return s;
  }

  void Directory(std::string_view bytes) {
    Reader r{bytes};
    Require(bytes.size() <= kMaxBytes && r.Take(4) == "TXB1", "invalid TXB magic or size");
    Require(r.Get(2) == 1, "unsupported TXB version");
    Require(r.Get(2) == 0, "unsupported TXB flags");
    Require(r.Get(4) == TX_CATALOG_HASH, "TXB catalog hash mismatch");
    Require(r.Get(4) == bytes.size(), "TXB total length mismatch");
    auto count = r.Get(1);
    auto start = 17 + count * 9;
    std::set<unsigned> tags;
    std::vector<std::pair<size_t, size_t>> ranges;
    for (size_t i = 0; i < count; ++i) {
      unsigned tag = r.Get(1);
      auto offset = r.Get(4);
      auto len = r.Get(4);
      Require(tags.insert(tag).second, "duplicate TXB section");
      Require(offset >= start && offset <= bytes.size() && len <= bytes.size() - offset,
              "TXB section out of bounds");
      if (len) {
        ranges.emplace_back(offset, offset + len);
      }
      if (tag < sections.size()) {
        sections[tag] = bytes.substr(offset, len);
      }
    }
    std::sort(ranges.begin(), ranges.end());
    for (auto [begin, end] : ranges) {
      Require(begin >= start, "overlapping TXB sections");
      start = end;
    }
    for (auto tag : {Section::Strings, Section::Nodes, Section::StaticProps, Section::Bindings,
                     Section::Exprs, Section::Components}) {
      Require(tags.contains(Index(tag)), "missing TXB section");
    }
  }

  void ReadPools() {
    Reader r{sections[Index(Section::Strings)]};
    auto count = r.Get(4);
    Require(count <= 20000, "too many template strings");
    Reader offsets{r.Take((count + 1) * 4)};
    size_t begin = offsets.Get(4);
    Require(!begin, "invalid first string offset");
    for (size_t i = 0; i < count; ++i) {
      size_t end = offsets.Get(4);
      Require(end >= begin && end <= r.bytes.size(), "invalid string pool offset");
      auto s = r.bytes.substr(begin, end - begin);
      json::MemoryStream stream(s.data(), s.size());
      while (stream.Tell() < s.size()) {
        unsigned cp;
        Require(json::UTF8<>::Decode(stream, &cp), "invalid UTF-8 string");
      }
      strings.push_back(s);
      begin = end;
    }
    Require(begin == r.bytes.size(), "trailing string bytes");
    Reader names{sections[Index(Section::Symbols)]};
    while (!names.bytes.empty()) {
      symbols.push_back(Lookup(names.Get(4)));
    }
    Reader expressions{sections[Index(Section::Exprs)]};
    while (!expressions.bytes.empty()) {
      Require(output.expressions.size() < 256, "too many binary expressions");
      std::shared_ptr<const CompiledExpression> expr;
      auto status = CompiledExpression::Restore(expressions.Text(), &expr);
      if (!status.ok()) {
        throw std::invalid_argument(status.message());
      }
      output.expressions.emplace(std::to_string(output.expressions.size()), std::move(expr));
    }
  }

  J Scalar(Tag tag, uint64_t payload) {
    switch (tag) {
      case Tag::Null:
        Require(!payload, "invalid null");
        return J();
      case Tag::Boolean:
        Require(payload < 2, "invalid boolean");
        return J(bool(payload));
      case Tag::Number: {
        auto d = std::bit_cast<double>(payload);
        CheckNumber(d);
        return J(d);
      }
      case Tag::Integer:
        Require(payload <= UINT32_MAX, "invalid integer");
        return J(std::bit_cast<int32_t>(static_cast<uint32_t>(payload)));
      case Tag::Float: {
        Require(payload <= UINT32_MAX, "invalid float payload");
        auto number = std::bit_cast<float>(static_cast<uint32_t>(payload));
        CheckNumber(number);
        return J(static_cast<double>(number));
      }
      case Tag::Rgb:
      case Tag::RgbUpper:
      case Tag::Rgba:
      case Tag::RgbaUpper: {
        bool rgb = tag == Tag::Rgb || tag == Tag::RgbUpper;
        Require(payload <= UINT32_MAX && (!rgb || (payload & 255) == 255), "invalid color payload");
        auto digits = (tag == Tag::RgbUpper || tag == Tag::RgbaUpper) ? "0123456789ABCDEF"
                                                                      : "0123456789abcdef";
        char color[9] = {'#'};
        for (int i = 0; i < 8; ++i) {
          color[1 + i] = digits[(payload >> (28 - 4 * i)) & 15];
        }
        return J(color, rgb ? 7 : 9, Alloc());
      }
      case Tag::String:
        return Str(Lookup(payload));
      case Tag::Expression: {
        Require(payload < output.expressions.size(), "invalid expression index");
        auto marker = "${" + std::to_string(payload) + "}";
        return J(marker.data(), marker.size(), Alloc());
      }
      default:
        throw std::invalid_argument("invalid binary value tag");
    }
  }

  J Value(Reader& r, size_t depth) {
    Require(++value_count <= 10000 && depth <= 32, "binary constant budget exceeded");
    auto tag = static_cast<Tag>(r.Get(1));
    if (tag != Tag::Array && tag != Tag::Object) {
      return Scalar(tag, tag == Tag::Number ? r.Get(8) : tag == Tag::Float ? r.Get(4) : r.Var());
    }
    J v(tag == Tag::Array ? json::kArrayType : json::kObjectType);
    auto count = r.Var();
    for (size_t i = 0; i < count; ++i) {
      if (tag == Tag::Array) {
        v.PushBack(Value(r, depth + 1), Alloc());
      } else {
        auto key = Str(Lookup(r.Var()));
        Add(v, std::move(key), Value(r, depth + 1));
      }
    }
    return v;
  }

  J Constant(uint64_t offset) {
    Require(offset < sections[Index(Section::Constants)].size(), "invalid constant offset");
    Reader r{sections[Index(Section::Constants)].substr(offset)};
    auto v = Value(r, 0);
    auto end = sections[Index(Section::Constants)].size() - r.bytes.size();
    Require(constant_ranges.emplace(offset, end).second, "duplicate constant offset");
    return v;
  }

  std::string_view Property(uint64_t id, unsigned domain) {
    Require(domain <= 1, "invalid property domain");
    if (id >= kSymbolBase) {
      Require(id - kSymbolBase < symbols.size(), "invalid property symbol");
      return symbols[id - kSymbolBase];
    }
    auto* p = PropertyById(id);
    Require(p && static_cast<unsigned>(p->domain) == domain, "invalid property ID");
    return p->name;
  }

  void Rows(Reader& node, Section section, size_t width, size_t& cursor, J& obj) {
    size_t first = node.Get(4);
    size_t count = node.Get(2);
    Require(first == cursor && first + count <= sections[Index(section)].size() / width,
            "invalid node record range");
    cursor += count;
    Reader r{sections[Index(section)].substr(first * width, count * width)};
    while (!r.bytes.empty()) {
      if (section == Section::Events) {
        auto name = Str(Lookup(r.Get(4)));
        auto action = r.Get(4);
        auto offset = r.Get(4);
        auto params = r.Get(2);
        auto mode = r.Get(1);
        Require(params <= 2 && (params != 0) == (offset != kNone) &&
                    (params != 2 || action == kNone) && mode <= 7 && (mode & 6) != 4,
                "invalid event record");
        J event(json::kObjectType);
        if (action != kNone) {
          event.AddMember("action", Str(Lookup(action)), Alloc());
        }
        if (params) {
          auto value = Constant(offset);
          Require(params != 2 || value.IsArray(), "invalid actions constant");
          event.AddMember(params == 2 ? Str("actions") : Str("params"), std::move(value), Alloc());
        }
        if (mode & 2) {
          event.AddMember("stopPropagation", bool(mode & 4), Alloc());
        }
        auto& events = Group(obj, "events");
        if (mode & 1) {
          Require(events.HasMember(name), "invalid capture parent");
          Add(events[name], Str("capture"), std::move(event));
        } else {
          Add(events, std::move(name), std::move(event));
        }
      } else {
        auto id = r.Get(2);
        auto domain = r.Get(1);
        auto tag = static_cast<Tag>(r.Get(1));
        auto key = Property(id, domain);
        auto payload = r.Get(section == Section::Bindings ? 4 : 8);
        if (section == Section::Bindings) {
          Require(static_cast<uint8_t>(tag) == 0, "invalid binding flags");
          tag = Tag::Expression;
        } else {
          Require(tag != Tag::Expression, "unexpected static expression");
        }
        auto v = tag == Tag::Compound ? Constant(payload) : Scalar(tag, payload);
        Add(Group(obj, domain ? "style" : "props"), Str(key), std::move(v));
      }
    }
  }

  void ReadNodes() {
    Reader r{sections[Index(Section::Nodes)]};
    auto count = r.Get(4);
    Require(count && count <= 10000 && r.bytes.size() == count * 34, "invalid binary node count");
    size_t props = 0;
    size_t bindings = 0;
    size_t events = 0;
    Reader names{sections[Index(Section::Components)]};
    std::vector<size_t> ancestors;
    for (size_t i = 0; i < count; ++i) {
      J obj(json::kObjectType);
      Require(r.Get(4) == i, "invalid prototype index");
      obj.AddMember("id", Str(Lookup(names.Var())), Alloc());
      auto parent = r.Get(4);
      auto type = r.Get(2);
      auto custom = r.Get(4);
      auto flag = r.Get(2);
      Require(type <= static_cast<unsigned>(ComponentType::kSwitch) && flag < 16,
              "invalid component type or flags");
      Require((type == static_cast<unsigned>(ComponentType::kCustom)) == (custom != kNone),
              "invalid custom component index");

      if (parent == kNone) {
        ancestors.clear();
      } else {
        while (!ancestors.empty() && ancestors.back() != parent) {
          ancestors.pop_back();
        }
        Require(!ancestors.empty() && ancestors.size() < 32,
                "invalid preorder parent index or depth");
      }
      ancestors.push_back(i);

      auto name =
          custom != kNone ? Lookup(custom) : ComponentName(static_cast<ComponentType>(type));
      obj.AddMember("type", Str(name), Alloc());
      if (flag & 2) {
        obj.AddMember("children", J(json::kArrayType), Alloc());
      }
      if (flag & 8) {
        Group(obj, "cells");
      }

      Rows(r, Section::StaticProps, 12, props, obj);
      Rows(r, Section::Bindings, 8, bindings, obj);
      Rows(r, Section::Events, 15, events, obj);
      nodes.push_back(std::move(obj));
      parents.push_back(parent);
      flags.push_back(flag);
    }

    sections[Index(Section::Components)] = names.bytes;
    Require(props * 12 == sections[Index(Section::StaticProps)].size() &&
                bindings * 8 == sections[Index(Section::Bindings)].size() &&
                events * 15 == sections[Index(Section::Events)].size(),
            "unclaimed node records");
  }

  void Assemble() {
    output.definition.SetObject();
    Reader defaults{sections[Index(Section::Defaults)]};
    while (!defaults.bytes.empty()) {
      auto index = defaults.Var();
      auto domain = defaults.Get(1);
      auto key = Property(defaults.Var(), domain);
      Require(index < nodes.size(), "invalid default node");
      auto d = Default(domain, key);
      Require(!d.IsNull(), "unknown property default");
      Add(Group(nodes[index], domain ? "style" : "props"), Str(key), std::move(d));
    }

    std::map<size_t, std::pair<std::string_view, J>> roots;
    std::set<size_t> cells;
    Reader entries{sections[Index(Section::Components)]};
    while (!entries.bytes.empty()) {
      auto tag = entries.Get(1);
      auto idx = entries.Var();
      auto arg = entries.Var();
      Require(idx < nodes.size(), "invalid component node index");
      if (!tag) {
        Require(idx && parents[idx] == kNone, "invalid component root");
        auto name = Lookup(arg);
        auto offset = entries.Get(4);
        J definition(json::kObjectType);
        if (offset != kNone) {
          definition.AddMember("props", Constant(offset), Alloc());
        }
        Require(roots.emplace(idx, std::make_pair(name, std::move(definition))).second,
                "duplicate component root");
      } else if (tag == 1) {
        Add(nodes[idx], Str("component"), Str(Lookup(arg)));
      } else if (tag == 2) {
        Require(arg < nodes.size() && parents[arg] == idx && (flags[idx] & 8) && flags[arg] == 4 &&
                    cells.insert(arg).second,
                "invalid cell node index");
      } else {
        throw std::invalid_argument("invalid component entry");
      }
    }

    for (size_t i = nodes.size(); i--;) {
      auto& node = nodes[i];
      if (flags[i] & 2) {
        auto children = node["children"].GetArray();
        if (children.Size() > 1) {
          std::reverse(children.Begin(), children.End());
        }
      }
      if (parents[i] == kNone) {
        if (i == 0) {
          output.definition.AddMember("root", node, Alloc());
        } else {
          auto it = roots.find(i);
          Require(it != roots.end(), "unclaimed component root");
          auto& [name, def] = it->second;
          def.AddMember("root", node, Alloc());
          Add(Group(output.definition, "components"), Str(name), std::move(def));
        }
      } else if (flags[i] & 4) {
        Require(cells.contains(i) && node.HasMember("component"), "missing cell entry");
        auto key = Str(Text(node["id"]));
        node.RemoveMember("id");
        node.RemoveMember("type");
        Add(nodes[parents[i]]["cells"], std::move(key), std::move(node));
      } else if (flags[i] & 1) {
        Add(nodes[parents[i]], Str("template"), std::move(node));
      } else {
        Require(flags[parents[i]] & 2, "invalid child parent");
        nodes[parents[i]]["children"].PushBack(node, Alloc());
      }
    }
    size_t end = 0;
    for (auto [start, next] : constant_ranges) {
      Require(start == end, "invalid constant range");
      end = next;
    }
    Require(end == sections[Index(Section::Constants)].size(), "unclaimed constant bytes");
    size_t count = 0;
    CheckInput(output.definition, count, 0);
  }
};
}  // namespace

Status CompileTemplateToBinary(std::string_view input, std::string* bytes) {
  try {
    Require(
        bytes && !input.empty() && input.size() <= kMaxJsonBytes && input.find('\0') == input.npos,
        "invalid template input");
    json::Document doc;
    doc.Parse<json::kParseValidateEncodingFlag | json::kParseIterativeFlag |
              json::kParseFullPrecisionFlag>(input.data(), input.size());
    Require(!doc.HasParseError() && doc.IsObject(), "invalid template JSON");
    auto& def = doc.HasMember("template") ? doc["template"] : static_cast<J&>(doc);
    size_t count = 0;
    CheckInput(def, count, 0);
    *bytes = Encoder{}.Encode(def);
    return Status::Ok();
  } catch (const std::exception& e) {
    return Status::InvalidArgument(e.what());
  }
}

Status DecodeTemplate(std::string_view bytes, DecodedTemplate* output) {
  try {
    Require(output, "missing binary output");
    Decoder decoder;
    decoder.Directory(bytes);
    decoder.ReadPools();
    decoder.ReadNodes();
    decoder.Assemble();
    *output = std::move(decoder.output);
    return Status::Ok();
  } catch (const std::exception& e) {
    return Status::InvalidArgument(e.what());
  }
}

Status ValidateBinaryTemplate(std::string_view bytes) {
  DecodedTemplate decoded;
  return DecodeTemplate(bytes, &decoded);
}
}  // namespace templatex
