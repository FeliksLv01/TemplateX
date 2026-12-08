#include "platform/common/render_batch.h"

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "core/value/json_value.h"

namespace templatex {
namespace {
using Writer = templatex_rapidjson::Writer<templatex_rapidjson::StringBuffer>;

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
    w.StartObject();
    std::visit(Overloaded{[&](const CreateNode& op) {
                            string("op", "create");
                            string("id", op.id);
                            string("type", op.type == ComponentType::kCustom
                                               ? op.custom_type
                                               : std::string(ComponentName(op.type)));
                          },
                          [&](const SetProperty& op) {
                            string("op", "property");
                            string("id", op.id);
                            string("domain",
                                   op.domain == PropertyDomain::kProps ? "props" : "style");
                            string("name", op.name);
                            w.Key("remove");
                            w.Bool(!op.value);
                            if (op.value) {
                              w.Key("value");
                              WriteJsonValue(w, *op.value);
                            }
                          },
                          [&](const SetEvent& op) {
                            string("op", "event");
                            string("id", op.id);
                            string("handle", op.handle);
                          },
                          [&](const InsertChild& op) {
                            string("op", "insert");
                            string("parent", op.parent);
                            string("child", op.child);
                            w.Key("index");
                            w.Uint64(op.index);
                          },
                          [&](const RemoveChild& op) {
                            string("op", "remove");
                            string("parent", op.parent);
                            string("child", op.child);
                          },
                          [&](const DeleteNode& op) {
                            string("op", "delete");
                            string("id", op.id);
                          },
                          [&](const SetRoot& op) {
                            string("op", "root");
                            string("id", op.id);
                          },
                          [&](const SetLayout& op) {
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
                          },
                          [&](const SetRootSize& op) {
                            string("op", "size");
                            w.Key("width");
                            w.Double(op.width);
                            w.Key("height");
                            w.Double(op.height);
                          }},
               mutation);
    w.EndObject();
  }
  w.EndArray();
  return {buffer.GetString(), buffer.GetSize()};
}
}  // namespace templatex
