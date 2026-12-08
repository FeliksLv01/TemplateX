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
  for (const auto& mutation : batch.mutations) {
    w.StartObject();
    std::visit(Overloaded{[&](const CreateNode& op) {
                            WriteJsonField(w, "op", "create");
                            WriteJsonField(w, "id", op.id);
                            WriteJsonField(w, "type",
                                           op.type == ComponentType::kCustom
                                               ? op.custom_type
                                               : ComponentName(op.type));
                          },
                          [&](const SetProperty& op) {
                            WriteJsonField(w, "op", "property");
                            WriteJsonField(w, "id", op.id);
                            WriteJsonField(w, "domain",
                                           op.domain == PropertyDomain::kProps ? "props" : "style");
                            WriteJsonField(w, "name", op.name);
                            WriteJsonField(w, "remove", !op.value);
                            if (op.value) {
                              WriteJsonField(w, "value", *op.value);
                            }
                          },
                          [&](const SetEvent& op) {
                            WriteJsonField(w, "op", "event");
                            WriteJsonField(w, "id", op.id);
                            WriteJsonField(w, "handle", op.handle);
                          },
                          [&](const InsertChild& op) {
                            WriteJsonField(w, "op", "insert");
                            WriteJsonField(w, "parent", op.parent);
                            WriteJsonField(w, "child", op.child);
                            WriteJsonField(w, "index", op.index);
                          },
                          [&](const RemoveChild& op) {
                            WriteJsonField(w, "op", "remove");
                            WriteJsonField(w, "parent", op.parent);
                            WriteJsonField(w, "child", op.child);
                          },
                          [&](const DeleteNode& op) {
                            WriteJsonField(w, "op", "delete");
                            WriteJsonField(w, "id", op.id);
                          },
                          [&](const SetRoot& op) {
                            WriteJsonField(w, "op", "root");
                            WriteJsonField(w, "id", op.id);
                          },
                          [&](const SetLayout& op) {
                            WriteJsonField(w, "op", "layout");
                            WriteJsonField(w, "id", op.id);
                            WriteJsonField(w, "x", op.x);
                            WriteJsonField(w, "y", op.y);
                            WriteJsonField(w, "width", op.width);
                            WriteJsonField(w, "height", op.height);
                          },
                          [&](const SetRootSize& op) {
                            WriteJsonField(w, "op", "size");
                            WriteJsonField(w, "width", op.width);
                            WriteJsonField(w, "height", op.height);
                          }},
               mutation);
    w.EndObject();
  }
  w.EndArray();
  return {buffer.GetString(), buffer.GetSize()};
}
}  // namespace templatex
