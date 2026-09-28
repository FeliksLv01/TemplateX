#include <emscripten/emscripten.h>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <exception>
#include <string>

#include "core/expression/expression_engine.h"

namespace json = templatex_rapidjson;

namespace {
using JsonValue = json::Value;
using Allocator = json::Document::AllocatorType;

templatex::Value FromJson(const JsonValue& input) {
  if (input.IsNull()) return templatex::Value();
  if (input.IsBool()) return templatex::Value(input.GetBool());
  if (input.IsNumber()) return templatex::Value(input.GetDouble());
  if (input.IsString()) {
    return templatex::Value(std::string(input.GetString(), input.GetStringLength()));
  }
  if (input.IsArray()) {
    templatex::Value::Array output;
    output.reserve(input.Size());
    for (const auto& item : input.GetArray()) output.push_back(FromJson(item));
    return templatex::Value(std::move(output));
  }
  templatex::Value::Object output;
  for (auto member = input.MemberBegin(); member != input.MemberEnd(); ++member) {
    output.emplace(std::string(member->name.GetString(), member->name.GetStringLength()),
                   FromJson(member->value));
  }
  return templatex::Value(std::move(output));
}

JsonValue ToJson(const templatex::Value& input, Allocator& allocator) {
  const auto& storage = input.storage();
  if (std::holds_alternative<std::monostate>(storage)) return JsonValue(json::kNullType);
  if (const auto* value = std::get_if<bool>(&storage)) return JsonValue(*value);
  if (const auto* value = std::get_if<double>(&storage)) return JsonValue(*value);
  if (const auto* value = std::get_if<std::string>(&storage)) {
    return JsonValue(value->data(), static_cast<json::SizeType>(value->size()), allocator);
  }
  if (const auto* value = std::get_if<templatex::Value::Array>(&storage)) {
    JsonValue output(json::kArrayType);
    for (const auto& item : *value) output.PushBack(ToJson(item, allocator), allocator);
    return output;
  }
  JsonValue output(json::kObjectType);
  for (const auto& [key, value] : std::get<templatex::Value::Object>(storage)) {
    JsonValue name(key.data(), static_cast<json::SizeType>(key.size()), allocator);
    output.AddMember(name, ToJson(value, allocator), allocator);
  }
  return output;
}

const char* Serialize(json::Document& document) {
  static std::string output;
  json::StringBuffer buffer;
  json::Writer<json::StringBuffer> writer(buffer);
  document.Accept(writer);
  output.assign(buffer.GetString(), buffer.GetSize());
  return output.c_str();
}

const char* Error(const char* phase, const std::string& message) {
  json::Document document(json::kObjectType);
  auto& allocator = document.GetAllocator();
  document.AddMember("ok", false, allocator);
  document.AddMember("phase", JsonValue(phase, allocator), allocator);
  document.AddMember(
      "error", JsonValue(message.data(), static_cast<json::SizeType>(message.size()), allocator),
      allocator);
  return Serialize(document);
}

const char* Evaluate(const char* source, const char* context_json) {
  json::Document context;
  const std::string input = context_json ? context_json : "";
  context.Parse<json::kParseFullPrecisionFlag>(input.data(), input.size());
  if (context.HasParseError()) return Error("data", "JSONParseError: invalid input data");
  if (!context.IsObject()) return Error("data", "TypeError: root input data must be an object");

  std::shared_ptr<const templatex::CompiledExpression> expression;
  auto status = templatex::CompiledExpression::Compile(source ? source : "", &expression);
  if (!status.ok()) return Error("compile", status.message());

  templatex::ExpressionResult result;
  status = expression->Evaluate(FromJson(context), &result);
  if (!status.ok()) {
    json::Document document(json::kObjectType);
    auto& allocator = document.GetAllocator();
    document.AddMember("ok", false, allocator);
    document.AddMember("phase", "evaluate", allocator);
    document.AddMember(
        "error",
        JsonValue(status.message().data(), static_cast<json::SizeType>(status.message().size()),
                  allocator),
        allocator);
    JsonValue reads(json::kArrayType);
    for (const auto& read : result.reads) {
      reads.PushBack(
          JsonValue(read.data(), static_cast<json::SizeType>(read.size()), allocator), allocator);
    }
    document.AddMember("reads", reads, allocator);
    document.AddMember("steps", static_cast<uint64_t>(result.steps), allocator);
    return Serialize(document);
  }

  json::Document document(json::kObjectType);
  auto& allocator = document.GetAllocator();
  document.AddMember("ok", true, allocator);
  document.AddMember("value", ToJson(result.value, allocator), allocator);
  JsonValue reads(json::kArrayType);
  for (const auto& read : result.reads) {
    reads.PushBack(
        JsonValue(read.data(), static_cast<json::SizeType>(read.size()), allocator), allocator);
  }
  document.AddMember("reads", reads, allocator);
  document.AddMember("steps", static_cast<uint64_t>(result.steps), allocator);
  return Serialize(document);
}
}  // namespace

extern "C" EMSCRIPTEN_KEEPALIVE const char* TemplateXExpressionEvaluate(
    const char* source, const char* context_json) {
  try {
    return Evaluate(source, context_json);
  } catch (const std::exception&) {
    return "{\"ok\":false,\"phase\":\"internal\",\"error\":\"expression WASM bridge failed\"}";
  } catch (...) {
    return "{\"ok\":false,\"phase\":\"internal\",\"error\":\"unknown expression WASM bridge failure\"}";
  }
}
