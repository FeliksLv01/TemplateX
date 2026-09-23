#include "core/shell/ui_operation_queue.h"

#include <map>
#include <set>
#include <vector>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using J = json::Value;
std::string Encode(const J& value) {
  json::StringBuffer buffer;
  json::Writer<json::StringBuffer> writer(buffer);
  value.Accept(writer);
  return {buffer.GetString(), buffer.GetSize()};
}
const J* Field(const J& value, const char* name) {
  if (!value.IsObject()) return nullptr;
  auto it = value.FindMember(name);
  return it == value.MemberEnd() ? nullptr : &it->value;
}
bool Index(const J& doc, std::map<std::string, const J*>* nodes, std::vector<std::string>* order) {
  auto array = Field(doc, "nodes");
  if (!array || !array->IsArray()) return false;
  for (const auto& node : array->GetArray()) {
    auto id = Field(node, "id");
    if (!id || !id->IsString()) return false;
    std::string key(id->GetString(), id->GetStringLength());
    if (!nodes->emplace(key, &node).second) return false;
    order->push_back(std::move(key));
  }
  return true;
}
}
std::string DiffSnapshot(const std::string& previous, const std::string& current) {
  if (previous.empty()) return current;
  json::Document before, after;
  before.Parse(previous.data(), previous.size()); after.Parse(current.data(), current.size());
  if (before.HasParseError() || after.HasParseError()) return current;
  std::map<std::string, const J*> old_nodes, new_nodes;
  std::vector<std::string> old_order, new_order;
  if (!Index(before, &old_nodes, &old_order) || !Index(after, &new_nodes, &new_order)) return current;
  auto revision = Field(after, "revision"), height = Field(after, "height");
  if (!revision || !revision->IsUint64() || !height || !height->IsNumber()) return current;
  json::Document delta; delta.SetObject(); auto& alloc = delta.GetAllocator();
  delta.AddMember("delta", true, alloc);
  delta.AddMember("revision", revision->GetUint64(), alloc);
  delta.AddMember("height", height->GetDouble(), alloc);
  J changes(json::kArrayType), removed(json::kArrayType);
  for (const auto& id : new_order) {
    auto old = old_nodes.find(id);
    if (old == old_nodes.end() || Encode(*old->second) != Encode(*new_nodes.at(id))) {
      J copy; copy.CopyFrom(*new_nodes.at(id), alloc); changes.PushBack(copy, alloc);
    }
  }
  for (const auto& id : old_order)
    if (!new_nodes.contains(id)) removed.PushBack(J(id.data(), static_cast<json::SizeType>(id.size()), alloc), alloc);
  delta.AddMember("nodes", changes, alloc); delta.AddMember("removed", removed, alloc);
  if (old_order != new_order) {
    J order(json::kArrayType);
    for (const auto& id : new_order) order.PushBack(J(id.data(), static_cast<json::SizeType>(id.size()), alloc), alloc);
    delta.AddMember("order", order, alloc);
  }
  return Encode(delta);
}
}
