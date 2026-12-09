#include <cmath>

#include "core/renderer/template_assembler_internal.h"

namespace templatex {

using namespace assembler_internal;

void TemplateAssembler::Impl::ExecuteActions(const std::vector<IRAction>& steps,
                                             const std::string& key, const Value& event,
                                             const EventBinding& target, Value::Array& actions) {
  for (const auto& step : steps) {
    auto found = current.events.find(key);
    // A preceding step may remove its own row. Remaining steps still see data and event.
    const auto* binding = found == current.events.end() ? nullptr : &found->second;
    auto scope = Context(
        state.root(), binding && binding->has_item ? &binding->item : nullptr,
        binding ? binding->index : 0, &event,
        binding && !binding->component_props.is_null() ? &binding->component_props : nullptr, true);
    if (const auto& when = step.when) {
      auto value = Evaluate(*when, scope, definition->bindings);
      auto flag = value.As<bool>();
      if (!flag) {
        Fail("when must evaluate to boolean");
      }
      if (!*flag) {
        continue;
      }
    }
    const auto& params = step.params;
    auto value = params ? Evaluate(*params, scope, definition->bindings) : Value(Value::Object{});
    scope = Value();  // Release the state snapshot before an indexed in-place edit.
    if (!value.Is<Value::Object>()) {
      Fail("params must evaluate to object");
    }
    auto type = std::get_if<std::string>(&step.type);
    const auto action = type ? ParseEnum<BuiltinAction>(*type) : std::nullopt;
    if (action == BuiltinAction::kSetState) {
      PatchValues(value);
    } else if (action == BuiltinAction::kEditList) {
      EditList(value);
    } else {
      // TXB1 also encoded expression-shaped action names as ordinals. The host
      // observes their original wire spelling, while the name itself is never evaluated.
      auto host_name =
          type ? *type : "${" + std::to_string(std::get<ExprRef>(step.type).index) + "}";
      actions.emplace_back(Value::Object{{"type", Value(std::move(host_name))},
                                         {"params_json", Value(EncodeOutput(value))},
                                         {"target_id", Value(target.target_id)},
                                         {"event_type", Value(target.name)}});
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
      auto input = ParseInput(payload);
      auto action = Field(input, "action");
      if (!target || target->type != ComponentType::kRichText || !action ||
          !action->Is<std::string>()) {
        Fail("invalid span action");
      }
      for (auto node = target; node; node = node->parent) {
        if (node->layout.display_none) {
          Fail("span target is hidden");
        }
      }
      const auto name = *action->As<std::string>();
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
      auto batch =
          EncodeOutput(Value(Value::Object{{"actions", Value(Value::Array{std::move(record)})}}));
      if (!host_actions) {
        return batch;
      }
      *host_actions = std::move(batch);
      return "{}";
    }
    std::string resolved_handle(handle);
    if (handle.starts_with("custom:")) {
      auto rest = handle.substr(7);
      auto colon = rest.rfind(':');
      if (colon == std::string_view::npos || colon == 0 || colon + 1 >= rest.size()) {
        Fail("invalid custom event handle");
      }
      const auto key =
          std::string(rest.substr(0, colon)) + "/" + std::string(rest.substr(colon + 1)) + "/";
      auto found = impl_->current.handles.find(key);
      if (found == impl_->current.handles.end()) {
        return "{}";
      }
      resolved_handle = found->second;
    }
    auto i = impl_->current.events.find(resolved_handle);
    if (i == impl_->current.events.end()) {
      Fail("stale, disabled or unknown event handle");
    }
    auto event_payload = ParseInput(payload);
    if (!event_payload.Is<Value::Object>()) {
      Fail("event payload must be object");
    }
    const auto target_binding = i->second;
    const auto event_name = target_binding.builtin_name;
    const bool gesture = IsGestureEvent(event_name);
    auto* target = impl_->elements.Find(target_binding.target_id);
    if (!target) {
      Fail("event target missing");
    }
    if (gesture && target->disabled) {
      Fail("event target is disabled");
    }
    if (target->type == ComponentType::kSlider &&
        (event_name == EventName::kChange || event_name == EventName::kChangeEnd)) {
      if (target->disabled) {
        Fail("slider is disabled");
      }
      auto value = Field(event_payload, "value");
      if (!value || !value->Is<double>() || !std::isfinite(*value->As<double>())) {
        Fail("slider payload.value must be a number");
      }
    } else if (target->type == ComponentType::kTabs && event_name == EventName::kChange) {
      auto index = Field(event_payload, "index");
      if (!index || !index->Is<double>() || !std::isfinite(*index->As<double>())) {
        Fail("tabs payload.index must be a number");
      }
    } else if (target->type != ComponentType::kCustom && event_name == EventName::kChange) {
      if (target->disabled) {
        Fail("change target is disabled");
      }
      auto checked = Field(event_payload, "checked");
      auto indeterminate = Field(event_payload, "indeterminate");
      if (!checked || !checked->Is<bool>()) {
        Fail("change payload.checked must be boolean");
      }
      if (indeterminate && !indeterminate->Is<bool>()) {
        Fail("change payload.indeterminate must be boolean");
      }
    }
    if (target->type != ComponentType::kCustom && event_name == EventName::kInput &&
        (target->disabled || target->read_only)) {
      Fail("input target is disabled or read-only");
    }
    if (target->type != ComponentType::kCustom && event_name == EventName::kInput) {
      auto value = Field(event_payload, "value");
      if (!value || !value->Is<std::string>()) {
        Fail("input payload.value must be string");
      }
    }
    std::vector<std::string> path;
    for (auto* node = target; node; node = node->parent) {
      if ((gesture || event_name == EventName::kInput || event_name == EventName::kChange ||
           event_name == EventName::kChangeEnd) &&
          node->layout.display_none) {
        Fail("event target is hidden");
      }
      if (gesture && !node->disabled) {
        path.emplace_back(event_name == EventName::kPress ? node->action
                                                          : std::string(node->long_press_action));
      } else {
        path.emplace_back();
      }
    }
    Value::Object merged;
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
      if (!listener) {
        return false;
      }
      Value event(Value::Object{{"type", Value(binding.name)},
                                {"payload", event_payload},
                                {"target", Value(target_binding.target_id)},
                                {"currentTarget", Value(binding.target_id)},
                                {"phase", Value(std::string(phase))}});
      if (listener->params) {
        auto context = impl_->Context(
            impl_->state.root(), binding.has_item ? &binding.item : nullptr, binding.index, &event,
            binding.component_props.is_null() ? nullptr : &binding.component_props);
        auto value = Evaluate(*listener->params, context, impl_->definition->bindings);
        auto object = value.As<Value::Object>();
        if (!object) {
          Fail("event params must evaluate to object");
        }
        for (const auto& [name, entry] : *object) {
          merged[name] = entry;
        }
      }
      if (listener->actions) {
        flush();
        impl_->ExecuteActions(*listener->actions, key, event, target_binding, actions);
      }
      return listener->stop;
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
      invoke(resolved_handle, false, "target");
    }
    flush();
    if (!actions.empty()) {
      auto batch = EncodeOutput(Value(Value::Object{{"actions", Value(std::move(actions))}}));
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
