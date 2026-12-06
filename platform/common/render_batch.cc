#include "platform/common/render_batch.h"

#include <type_traits>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace templatex {
namespace {
using Writer = templatex_rapidjson::Writer<templatex_rapidjson::StringBuffer>;

void ValueJSON(Writer& w, const Value& value) {
  if (value.is_null()) {
    w.Null();
  } else if (auto v = std::get_if<bool>(&value.storage())) {
    w.Bool(*v);
  } else if (auto v = std::get_if<double>(&value.storage())) {
    w.Double(*v);
  } else if (auto v = std::get_if<std::string>(&value.storage())) {
    w.String(v->data(), v->size());
  } else if (auto v = std::get_if<Value::Array>(&value.storage())) {
    w.StartArray();
    for (const auto& child : *v) {
      ValueJSON(w, child);
    }
    w.EndArray();
  } else {
    w.StartObject();
    for (const auto& [key, child] : std::get<Value::Object>(value.storage())) {
      w.Key(key.data(), key.size());
      ValueJSON(w, child);
    }
    w.EndObject();
  }
}
}  // namespace

std::string EncodeRenderBatch(const RenderBatch& batch) {
  templatex_rapidjson::StringBuffer buffer;
  Writer w(buffer);
  w.StartArray();
  auto string = [&](const char* key, const std::string& value) {
    w.Key(key);
    w.String(value.data(), value.size());
  };
  for (const auto& mutation : batch.mutations) {
    std::visit(
        [&](const auto& op) {
          using T = std::decay_t<decltype(op)>;
          w.StartObject();
          if constexpr (std::is_same_v<T, CreateNode>) {
            string("op", "create");
            string("id", op.id);
            string("type", op.type == ComponentType::kCustom ? op.custom_type
                                                             : std::string(ComponentName(op.type)));
          } else if constexpr (std::is_same_v<T, SetProperty>) {
            string("op", "property");
            string("id", op.id);
            string("domain", op.domain == PropertyDomain::kProps ? "props" : "style");
            string("name", op.name);
            w.Key("remove");
            w.Bool(!op.value);
            if (op.value) {
              w.Key("value");
              ValueJSON(w, *op.value);
            }
          } else if constexpr (std::is_same_v<T, SetEvent>) {
            string("op", "event");
            string("id", op.id);
            string("handle", op.handle);
          } else if constexpr (std::is_same_v<T, InsertChild> || std::is_same_v<T, RemoveChild>) {
            string("op", std::is_same_v<T, InsertChild> ? "insert" : "remove");
            string("parent", op.parent);
            string("child", op.child);
            if constexpr (std::is_same_v<T, InsertChild>) {
              w.Key("index");
              w.Uint64(op.index);
            }
          } else if constexpr (std::is_same_v<T, DeleteNode> || std::is_same_v<T, SetRoot>) {
            string("op", std::is_same_v<T, DeleteNode> ? "delete" : "root");
            string("id", op.id);
          } else if constexpr (std::is_same_v<T, SetLayout>) {
            string("op", "layout");
            string("id", op.id);
            w.Key("x");
            w.Double(op.x);
            w.Key("y");
            w.Double(op.y);
            w.Key("width");
            w.Double(op.width);
            w.Key("height");
            w.Double(op.height);
          } else if constexpr (std::is_same_v<T, SetRootSize>) {
            string("op", "size");
            w.Key("width");
            w.Double(op.width);
            w.Key("height");
            w.Double(op.height);
          }
          w.EndObject();
        },
        mutation);
  }
  w.EndArray();
  return {buffer.GetString(), buffer.GetSize()};
}
}  // namespace templatex
