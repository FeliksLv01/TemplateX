#ifndef TEMPLATEX_PLATFORM_ANDROID_RENDER_PARCEL_H_
#define TEMPLATEX_PLATFORM_ANDROID_RENDER_PARCEL_H_

#include <bit>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "core/renderer/render_batch.h"

namespace templatex::android {
// Private JNI wire format. TXRenderParcel.kt reads the same tags and little-endian fields.
class RenderParcel {
 public:
  explicit RenderParcel(const RenderBatch& batch) {
    for (const auto& mutation : batch.mutations) {
      std::visit([this](const auto& op) { Write(op); }, mutation);
    }
  }

  std::vector<uint8_t> bytes;

 private:
  template <typename T>
  void Word(T value) {
    for (size_t i = 0; i < sizeof(T); ++i) {
      bytes.push_back(static_cast<uint8_t>(value >> (8 * i)));
    }
  }

  void Count(size_t size) {
    if (size > std::numeric_limits<int32_t>::max()) {
      throw std::length_error("parcel field too large");
    }
    Word(static_cast<uint32_t>(size));
  }

  void Text(std::string_view value) {
    Count(value.size());
    bytes.insert(bytes.end(), value.begin(), value.end());
  }

  void Field(const Value& value) {
    if (value.is_null()) {
      bytes.push_back(0);
    } else if (auto v = std::get_if<bool>(&value.storage())) {
      bytes.push_back(*v ? 2 : 1);
    } else if (auto v = std::get_if<double>(&value.storage())) {
      bytes.push_back(3);
      Word(std::bit_cast<uint64_t>(*v));
    } else if (auto v = std::get_if<std::string>(&value.storage())) {
      bytes.push_back(4);
      Text(*v);
    } else if (auto v = std::get_if<Value::Array>(&value.storage())) {
      bytes.push_back(5);
      Count(v->size());
      for (const auto& item : *v) {
        Field(item);
      }
    } else {
      const auto& object = std::get<Value::Object>(value.storage());
      bytes.push_back(6);
      Count(object.size());
      for (const auto& [key, item] : object) {
        Text(key);
        Field(item);
      }
    }
  }

  void Write(const CreateNode& op) {
    bytes.push_back(0);
    Text(op.id);
    Text(op.type == ComponentType::kCustom ? std::string_view(op.custom_type)
                                           : ComponentName(op.type));
  }

  void Write(const SetProperty& op) {
    bytes.push_back(1);
    Text(op.id);
    bytes.push_back(op.domain == PropertyDomain::kProps ? 0 : 1);
    Text(op.name);
    if (op.value) {
      Field(*op.value);
    } else {
      bytes.push_back(7);
    }
  }

  void Write(const SetEvent& op) {
    bytes.push_back(2);
    Text(op.id);
    Text(op.handle);
  }

  void Write(const InsertChild& op) {
    bytes.push_back(3);
    Text(op.parent);
    Text(op.child);
    Count(op.index);
  }

  void Write(const RemoveChild& op) {
    bytes.push_back(4);
    Text(op.parent);
    Text(op.child);
  }

  void Write(const DeleteNode& op) {
    bytes.push_back(5);
    Text(op.id);
  }

  void Write(const SetRoot& op) {
    bytes.push_back(6);
    Text(op.id);
  }

  void Write(const SetLayout& op) {
    bytes.push_back(7);
    Text(op.id);
    for (float value : {op.x, op.y, op.width, op.height}) {
      Word(std::bit_cast<uint32_t>(value));
    }
  }

  void Write(const SetRootSize& op) {
    bytes.push_back(8);
    Word(std::bit_cast<uint32_t>(op.width));
    Word(std::bit_cast<uint32_t>(op.height));
  }
};
}  // namespace templatex::android

#endif  // TEMPLATEX_PLATFORM_ANDROID_RENDER_PARCEL_H_
