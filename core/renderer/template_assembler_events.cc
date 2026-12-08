#include <cmath>

#include "core/renderer/template_assembler_internal.h"
#include "core/value/json_value.h"

namespace templatex {

using namespace assembler_internal;

void TemplateAssembler::Impl::ExecuteActions(const J& steps, const std::string& key,
                                             const Value& event, const EventBinding& target,
                                             Value::Array& actions) {
  for (const auto& step : steps.GetArray()) {
    auto found = current.events.find(key);
    // A preceding step may remove its own row. Remaining steps still see data and event.
    const auto* binding = found == current.events.end() ? nullptr : &found->second;
    auto scope = Context(
        state.root(), binding && binding->has_item ? &binding->item : nullptr,
        binding ? binding->index : 0, &event,
        binding && !binding->component_props.is_null() ? &binding->component_props : nullptr, true);
    if (auto when = JsonField(step, "when")) {
      auto value = Evaluate(*when, scope, cache);
      auto flag = value.As<bool>();
      if (!flag) {
        Fail("when must evaluate to boolean");
      }
      if (!*flag) {
        continue;
      }
    }
    auto params = JsonField(step, "params");
    auto value = params ? Evaluate(*params, scope, cache) : Value(Value::Object{});
    scope = Value();  // Release the state snapshot before an indexed in-place edit.
    if (!value.Is<Value::Object>()) {
      Fail("params must evaluate to object");
    }
    auto type = Text(step, "type");
    if (type == "setState") {
      PatchValues(value);
    } else {
      json::Document doc;
      auto json = ValueToJson(value, doc.GetAllocator());
      if (type == "editList") {
        EditList(json);
      } else {
        actions.emplace_back(Value::Object{{"type", Value(type)},
                                           {"params_json", Value(EncodeJson(json))},
                                           {"target_id", Value(target.target_id)},
                                           {"event_type", Value(target.name)}});
      }
    }
  }
}

std::string TemplateAssembler::Dispatch(std::string_view handle, std::string_view payload,
                                        std::string* host_actions) {
  if (host_actions) {
    host_actions->clear();
  }
  try {
    if (!impl_->loaded) {
      Fail("no template loaded");
    }
    if (handle.starts_with("span:")) {
      const auto id = std::string(handle.substr(5));
      const auto* target = impl_->elements.Find(id);
      auto input = Parse(payload);
      auto action = input.IsObject() ? JsonField(input, "action") : nullptr;
      if (!target || target->type != ComponentType::kRichText || !action || !action->IsString()) {
        Fail("invalid span action");
      }
      for (auto node = target; node; node = node->parent) {
        if (node->layout.display_none) {
          Fail("span target is hidden");
        }
      }
      const auto name = JsonString(*action);
      bool found = false;
      for (const auto& span : target->RichSpans().Get()) {
        const auto& fields = *span.As<Value::Object>();
        auto it = fields.find("action");
        if (it != fields.end() && it->second == Value(name)) {
          found = true;
          break;
        }
      }
      if (!found) {
        Fail("stale span action");
      }
      Value record(Value::Object{{"type", Value(name)},
                                 {"params_json", Value(std::string("{}"))},
                                 {"target_id", Value(id)},
                                 {"event_type", Value(std::string("spanPress"))}});
      json::Document doc;
      auto batch = EncodeJson(
          ValueToJson(Value(Value::Object{{"actions", Value(Value::Array{std::move(record)})}}),
                      doc.GetAllocator()));
      if (!host_actions) {
        return batch;
      }
      *host_actions = std::move(batch);
      return "{}";
    }
    auto i = impl_->current.events.find(std::string(handle));
    if (i == impl_->current.events.end()) {
      Fail("stale, disabled or unknown event handle");
    }
    auto event_payload = Parse(payload);
    if (!event_payload.IsObject()) {
      Fail("event payload must be object");
    }
    const auto target_binding = i->second;
    const bool gesture = IsGestureEvent(target_binding.name);
    auto* target = impl_->elements.Find(target_binding.target_id);
    if (!target) {
      Fail("event target missing");
    }
    if (gesture && target->disabled) {
      Fail("event target is disabled");
    }
    if (target->type == ComponentType::kSlider &&
        (target_binding.name == "change" || target_binding.name == "changeEnd")) {
      if (target->disabled) {
        Fail("slider is disabled");
      }
      auto value = JsonField(event_payload, "value");
      if (!value || !value->IsNumber() || !std::isfinite(value->GetDouble())) {
        Fail("slider payload.value must be a number");
      }
    } else if (target->type == ComponentType::kTabs && target_binding.name == "change") {
      auto index = JsonField(event_payload, "index");
      if (!index || !index->IsNumber() || !std::isfinite(index->GetDouble())) {
        Fail("tabs payload.index must be a number");
      }
    } else if (target_binding.name == "change") {
      if (target->disabled) {
        Fail("change target is disabled");
      }
      auto checked = JsonField(event_payload, "checked");
      auto indeterminate = JsonField(event_payload, "indeterminate");
      if (!checked || !checked->IsBool()) {
        Fail("change payload.checked must be boolean");
      }
      if (indeterminate && !indeterminate->IsBool()) {
        Fail("change payload.indeterminate must be boolean");
      }
    }
    if (target_binding.name == "input" && (target->disabled || target->read_only)) {
      Fail("input target is disabled or read-only");
    }
    if (target_binding.name == "input") {
      auto value = JsonField(event_payload, "value");
      if (!value || !value->IsString()) {
        Fail("input payload.value must be string");
      }
    }
    std::vector<std::string> path;
    for (auto* node = target; node; node = node->parent) {
      if ((gesture || target_binding.name == "input" || target_binding.name == "change" ||
           target_binding.name == "changeEnd") &&
          node->layout.display_none) {
        Fail("event target is hidden");
      }
      if (gesture && !node->disabled) {
        path.emplace_back(target_binding.name == "press" ? node->action
                                                         : std::string(node->long_press_action));
      } else {
        path.emplace_back();
      }
    }
    Value::Object merged;
    const auto payload_value = ValueFromJson(event_payload);
    Value::Array actions;
    auto flush = [&] {
      if (!merged.empty()) {
        impl_->PatchValues(Value(std::move(merged)));
        merged.clear();
      }
    };
    auto invoke = [&](const std::string& key, bool capture, std::string_view phase) {
      auto found = impl_->current.events.find(key);
      if (found == impl_->current.events.end()) {
        return false;
      }
      const auto binding = found->second;
      auto listener = capture ? binding.capture : binding.listener;
      Value event(Value::Object{{"type", Value(binding.name)},
                                {"payload", payload_value},
                                {"target", Value(target_binding.target_id)},
                                {"currentTarget", Value(binding.target_id)},
                                {"phase", Value(std::string(phase))}});
      if (listener.params) {
        auto context = impl_->Context(
            impl_->state.root(), binding.has_item ? &binding.item : nullptr, binding.index, &event,
            binding.component_props.is_null() ? nullptr : &binding.component_props);
        auto value = Evaluate(*listener.params, context, impl_->cache);
        auto object = value.As<Value::Object>();
        if (!object) {
          Fail("event params must evaluate to object");
        }
        for (const auto& [name, entry] : *object) {
          merged[name] = entry;
        }
      }
      if (listener.actions) {
        flush();
        impl_->ExecuteActions(*listener.actions, key, event, target_binding, actions);
      }
      return listener.stop;
    };
    bool stopped = false;
    if (gesture) {
      for (size_t n = path.size(); n > 1 && !stopped; --n) {
        stopped = invoke(path[n - 1], true, "capture");
      }
      if (!stopped) {
        auto captured = invoke(path.front(), true, "target");
        stopped = invoke(path.front(), false, "target") || captured;
      }
      for (size_t n = 1; n < path.size() && !stopped; ++n) {
        stopped = invoke(path[n], false, "bubble");
      }
    } else {
      invoke(std::string(handle), false, "target");
    }
    flush();
    if (!actions.empty()) {
      json::Document doc;
      auto batch = EncodeJson(ValueToJson(
          Value(Value::Object{{"actions", Value(std::move(actions))}}), doc.GetAllocator()));
      if (!host_actions) {
        return batch;
      }
      *host_actions = std::move(batch);
    }
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal dispatch failure");
  }
}

}  // namespace templatex
