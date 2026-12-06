#include "core/shell/prefetch_cache.h"

#include <cmath>

namespace templatex {
namespace {
std::unique_ptr<PrefetchedTemplate> Build(std::string json, float width, size_t initial_count,
                                          std::string theme, TXTypedTextMeasurer measurer,
                                          size_t binary_size) {
  if (!std::isfinite(width) || width < 160 || width > 4096) {
    return {};
  }
  auto assembler = std::make_unique<TemplateAssembler>();
  if (!theme.empty() && assembler->UpdateTheme(theme) != "{}") {
    return {};
  }
  auto input = std::string_view(json);
  auto result = binary_size == std::string::npos
                    ? assembler->Load(input, initial_count)
                    : assembler->LoadBinary(input.substr(0, binary_size), input.substr(binary_size),
                                            initial_count);
  if (result != "{}") {
    return {};
  }
  auto layout = std::make_unique<LayoutContext>(true);
  if (assembler->PrepareRender(width, false, measurer)(nullptr, nullptr, *layout) != "{}") {
    return {};
  }
  auto batch = layout->TakeRenderBatch();
  if (binary_size != std::string::npos) {
    json = PrefetchCache::BinaryIdentity(input.substr(0, binary_size), input.substr(binary_size));
  }
  return std::make_unique<PrefetchedTemplate>(std::move(json), std::move(theme), width, measurer,
                                              std::move(assembler), std::move(layout),
                                              std::move(batch));
}
}  // namespace

std::string PrefetchCache::Key(std::string_view explicit_key, std::string_view json) {
  return explicit_key.empty() ? "content/" + std::to_string(std::hash<std::string_view>{}(json))
                              : "key/" + std::string(explicit_key);
}

std::unique_ptr<PrefetchedTemplate> PrefetchCache::RemoveReady(const std::string& key) {
  for (auto it = ready_.begin(); it != ready_.end(); ++it) {
    if (it->first == key) {
      auto result = std::move(it->second);
      ready_.erase(it);
      return result;
    }
  }
  return {};
}

uint64_t PrefetchCache::Reserve(std::string key) {
  std::unique_ptr<PrefetchedTemplate> retired;
  std::lock_guard lock(mutex_);
  retired = RemoveReady(key);
  return pending_[std::move(key)] = ++sequence_;
}

bool PrefetchCache::Prepare(const std::string& key, uint64_t ticket, std::string json, float width,
                            size_t initial_count, std::string theme, TXTypedTextMeasurer measurer) {
  return PrepareInput(key, ticket, std::move(json), width, initial_count, std::move(theme),
                      measurer, std::string::npos);
}

std::string PrefetchCache::BinaryIdentity(std::string_view bytes, std::string_view data) {
  return "TXB/" + std::to_string(bytes.size()) + "/" + std::string(bytes).append(data);
}

bool PrefetchCache::PrepareBinary(const std::string& key, uint64_t ticket, std::string bytes,
                                  std::string data, float width, size_t count, std::string theme,
                                  TXTypedTextMeasurer measurer) {
  return PrepareInput(key, ticket, bytes + data, width, count, std::move(theme), measurer,
                      bytes.size());
}

bool PrefetchCache::PrepareInput(const std::string& key, uint64_t ticket, std::string json,
                                 float width, size_t initial_count, std::string theme,
                                 TXTypedTextMeasurer measurer, size_t binary_size) {
  auto current = [&] {
    auto it = pending_.find(key);
    return it != pending_.end() && it->second == ticket;
  };
  {
    std::lock_guard lock(mutex_);
    if (!current()) {
      return false;
    }
  }
  std::unique_ptr<PrefetchedTemplate> product;
  try {
    product = Build(std::move(json), width, initial_count, std::move(theme), measurer, binary_size);
  } catch (...) {
    // A speculative failure is a miss. Retire only this reservation.
  }
  std::lock_guard lock(mutex_);
  if (!current()) {
    return false;
  }
  pending_.erase(key);
  if (!product) {
    return false;
  }
  ready_.emplace_front(key, std::move(product));
  if (ready_.size() > 20) {
    // Release Yoga and assembler state after unlocking.
    product = std::move(ready_.back().second);
    ready_.pop_back();
  }
  return true;
}

std::unique_ptr<PrefetchedTemplate> PrefetchCache::Consume(const std::string& key,
                                                           std::string_view json, float width,
                                                           std::string_view theme,
                                                           TXTypedTextMeasurer measurer) {
  std::lock_guard lock(mutex_);
  for (auto it = ready_.begin(); it != ready_.end(); ++it) {
    const auto& item = *it->second;
    if (it->first == key && item.width == width && item.theme == theme &&
        item.measurer == measurer && item.json == json) {
      auto result = std::move(it->second);
      ready_.erase(it);
      return result;
    }
  }
  return {};
}

void PrefetchCache::Cancel(const std::string& key) {
  std::unique_ptr<PrefetchedTemplate> retired;
  std::lock_guard lock(mutex_);
  pending_.erase(key);
  retired = RemoveReady(key);
}

void PrefetchCache::Clear() {
  decltype(ready_) retired;
  std::lock_guard lock(mutex_);
  pending_.clear();
  retired.swap(ready_);
}
}  // namespace templatex
