#include <algorithm>

#include "core/renderer/template_assembler_internal.h"

namespace templatex {

using namespace assembler_internal;

namespace {

// Count only cheap cells toward the reuse pool. A virtual descendant may grow
// independently, so its owning section must leave with the requested window.
bool FitsReuseBudget(const Element& node, size_t& remaining) {
  if (remaining == 0 || node.virtual_list) {
    return false;
  }
  --remaining;
  return std::all_of(node.children.begin(), node.children.end(),
                     [&](const auto& child) { return FitsReuseBudget(*child, remaining); });
}

}  // namespace

Value TemplateAssembler::Impl::ListMetadata(const std::string& list_id, const ListModel& model,
                                            const Value::Object& obj, const std::string& id) {
  if (id.empty() || id.find('/') != std::string::npos) {
    Fail("invalid list item key");
  }
  auto type = obj.find("type");
  auto type_name = type == obj.end() ? nullptr : type->second.As<std::string>();
  if (!type_name || type_name->empty() || type_name->find('/') != std::string::npos) {
    Fail("list item type must be nonempty string without slash");
  }
  auto cell = Find(*model.cells, *type_name);
  if (!cell) {
    Fail("unknown list cell type: " + *type_name);
  }
  auto prefix = list_id + "/" + id + "/" + *type_name + "/";
  if (!cell->error.empty()) {
    Fail(cell->error);
  }
  const auto& component_name = cell->component;
  auto definition = model.composites ? Find(*model.composites, component_name) : nullptr;
  if (!definition) {
    Fail("unknown composite component: " + component_name);
  }
  const auto& root = definition->root;
  const auto& root_id = root.id;
  auto estimated_dimension = [&](const char* name) {
    auto value = Find(root.style, name);
    auto n = value && value->literal() ? value->literal()->AsNumber() : std::nullopt;
    return n && *n > 0 ? *n : 44.0;
  };
  auto full_span_it = obj.find("fullSpan");
  const bool full_span = full_span_it != obj.end() && full_span_it->second.AsBool().value_or(false);
  Value::Object meta{{"id", Value(prefix + "cell/" + root_id)},
                     {"key", Value(id)},
                     {"type", Value(*type_name)},
                     {"estimatedHeight", Value(estimated_dimension("height"))},
                     {"estimatedWidth", Value(estimated_dimension("width"))}};
  if (full_span) {
    meta.emplace("fullSpan", Value(true));
  }
  return Value(std::move(meta));
}

const Value::Array& TemplateAssembler::Impl::Rows(const ListModel& model, const Value& state) {
  const auto& value = model.field ? state.As<Value::Object>()->at(*model.field) : model.rows;
  return *value.As<Value::Array>();
}

std::shared_ptr<Element> TemplateAssembler::Impl::BuildListCell(
    const std::string& list_id, const ListModel& model, size_t i, const Value& state,
    const ExpressionTable& expressions, Snapshot& out, const std::set<size_t>* affected) {
  const auto& row = Rows(model, state).at(i);
  const auto& obj = *row.As<Value::Object>();
  const auto& key = *obj.at("key").As<std::string>();
  const auto& type = *obj.at("type").As<std::string>();
  auto cell = Find(*model.cells, type);
  const auto& component_name = cell->component;
  auto definition = Find(*model.composites, component_name);
  auto prefix = list_id + "/" + key + "/" + type + "/";
  const auto& stack = model.stack;
  const auto* component_props = model.component_props.is_null() ? nullptr : &model.component_props;
  const auto& previous = current.handles;
  if (std::find(stack.begin(), stack.end(), component_name) != stack.end()) {
    Fail("recursive composite component: " + component_name);
  }
  if (!cell->valid_props) {
    Fail("component props must be object");
  }
  Value::Object values;
  const auto parent_context = Context(state, &row, i, nullptr, component_props);
  for (const auto& [name, expected] : definition->props) {
    auto source = Find(cell->props, name);
    if (!source) {
      Fail("missing component prop: " + component_name + "." + name);
    }
    auto value = Resolve({prefix + "cell", nullptr, source, row, i, true}, parent_context,
                         expressions, out, component_props, affected);
    if (!MatchesType(value, expected)) {
      Fail("component prop " + component_name + "." + name + " must be " + expected);
    }
    values.emplace(std::move(name), std::move(value));
  }
  for (const auto& [name, source] : cell->props) {
    if (!Find(definition->props, name)) {
      Fail("unknown component prop: " + component_name + "." + name);
    }
  }
  auto next_stack = stack;
  next_stack.push_back(component_name);
  Value scope(std::move(values));
  return Build(definition->root, model.composites, state, expressions, out, previous, &row, i,
               prefix + "cell/", model.depth + 1, &scope, std::move(next_stack), affected);
}

void TemplateAssembler::Impl::RefreshRow(const std::string& field, const std::string& key,
                                         size_t position, bool insert, const Value& old) {
  const auto affected = current.dependencies.ConsumersFor("/data/" + EscapePointerSegment(field));
  if (affected.empty()) {
    return;
  }
  const auto& binding = current.bindings[*affected.begin()];
  auto found = current.lists.find(binding.id);
  if (affected.size() != 1 || !binding.property || binding.property->id != PropertyId::kItems ||
      found == current.lists.end() || found->second->field != field) {
    // Arbitrary expressions can consume the edited field outside a cell.
    const RowEdit edit{field, key, position, insert};
    Publish(BuildTree(*definition, state.root(), true, &affected, &edit), true);
    return;
  }
  const auto& name = found->first;
  const auto& model = *found->second;
  const auto& rows = Rows(model, state.root());
  if (rows.size() > 10000) {
    Fail("virtual list exceeds 10000 rows");
  }
  if (!insert && rows[position] == old) {
    return;
  }
  const auto& obj = *rows[position].As<Value::Object>();
  auto metadata = ListMetadata(name, model, obj, key);
  auto* list = elements.Find(name);
  const auto prefix = name + "/" + key + "/";
  auto children = list->children;
  std::vector<size_t> rebuild;
  std::set<std::string, std::less<>> removed;
  const auto window = list_windows.find(name);
  if (insert) {
    children.clear();
    if (window != list_windows.end()) {
      auto [first, count] = window->second;
      for (size_t i = std::min(first, rows.size()); i < rows.size() && i - first < count; ++i) {
        if (i < position) {
          const auto& id = list->list_items[i].As<Value::Object>()->at("id");
          const auto it =
              std::find_if(list->children.begin(), list->children.end(),
                           [&](const auto& child) { return child->id == *id.As<std::string>(); });
          if (it != list->children.end()) {
            children.push_back(*it);
            continue;
          }
        }
        rebuild.push_back(i);
      }
    }
    for (const auto& child : list->children) {
      if (std::find(children.begin(), children.end(), child) == children.end()) {
        auto end = child->id.find('/', name.size() + 1);
        removed.insert(child->id.substr(0, end + 1));
      }
    }
  } else {
    auto cached = std::find_if(children.begin(), children.end(),
                               [&](const auto& child) { return child->id.starts_with(prefix); });
    if (cached != children.end()) {
      removed.insert(prefix);
      if (window != list_windows.end() && position >= window->second.first &&
          position - window->second.first < window->second.second) {
        rebuild.push_back(position);
      } else {
        children.erase(cached);
      }
    }
  }
  if (!removed.empty() || !rebuild.empty()) {
    Snapshot candidate = current;
    candidate.Keep([&](const std::string& id) {
      return std::none_of(removed.begin(), removed.end(),
                          [&](const auto& root) { return id.starts_with(root); });
    });
    for (auto i : rebuild) {
      auto child =
          BuildListCell(name, model, i, state.root(), definition->bindings, candidate, &affected);
      if (insert) {
        children.push_back(std::move(child));
      } else {
        *std::find_if(children.begin(), children.end(), [&](const auto& node) {
          return node->id.starts_with(prefix);
        }) = std::move(child);
      }
    }
    const auto status = elements.ReplaceChildren(name, children);
    if (!status.ok()) {
      Fail(status.message());
    }
    candidate.ids.clear();
    current = std::move(candidate);
  }
  elements.EditListMetadata(*list, position, insert, std::move(metadata));
}

void TemplateAssembler::Impl::EditList(const Value& edit) {
  if (!loaded) {
    Fail("load a template before editing a list");
  }
  Keys(edit, {"field", "replace", "insert", "before"});
  auto name = Field(edit, "field");
  const auto field = std::string(name ? name->AsString().value_or("") : "");
  if (field.empty()) {
    Fail("list edit requires a nonempty field");
  }
  const auto* insert = Field(edit, "insert");
  const auto* replace = Field(edit, "replace");
  const auto* before = Field(edit, "before");
  if ((insert == nullptr) == (replace == nullptr) ||
      (before && (!insert || !before->Is<std::string>()))) {
    Fail("expected one replacement or insertion with optional before key");
  }
  const auto& row = insert ? *insert : *replace;
  if (!row.Is<Value::Object>()) {
    Fail("list edit requires a row object");
  }
  auto key_field = Find(*row.As<Value::Object>(), "key");
  const auto key = std::string(key_field ? key_field->AsString().value_or("") : "");
  if (key.empty()) {
    Fail("list edit requires a nonempty key");
  }
  auto status = state.EditRow(field, key, row, insert != nullptr,
                              before ? std::optional(*before->As<std::string>()) : std::nullopt,
                              [&](size_t position, const Value& old) {
                                try {
                                  RefreshRow(field, key, position, insert != nullptr, old);
                                  return Status::Ok();
                                } catch (const Failure& failure) {
                                  return Status::InvalidArgument(failure.message);
                                } catch (...) {
                                  return Status::Internal("internal list edit failure");
                                }
                              });
  if (!status.ok()) {
    Fail(status.message());
  }
}

std::string TemplateAssembler::SetListWindow(std::string_view list_id, size_t first, size_t count) {
  try {
    if (!impl_->loaded) {
      Fail("no template loaded");
    }
    auto* list = impl_->elements.Find(list_id);
    if (!list || list->type != ComponentType::kList || !list->virtual_list) {
      Fail("unknown virtual list: " + std::string(list_id));
    }
    if (count > 32) {
      Fail("virtual list window exceeds 32 cells");
    }
    auto name = std::string(list_id);
    auto old = impl_->list_windows.find(name);
    if (old != impl_->list_windows.end() && old->second == std::pair(first, count)) {
      return "{}";
    }
    auto previous = old == impl_->list_windows.end() ? std::optional<std::pair<size_t, size_t>>()
                                                     : std::optional(old->second);
    impl_->list_windows[name] = {first, count};
    try {
      // Window movement never rebuilds instance input or evaluates unrelated
      // bindings. The bounded available-cell pool retains recent keyed cells.
      auto candidate = impl_->current;
      const auto* target = list;
      std::vector<std::shared_ptr<Element>> children;
      const auto& model = *candidate.lists.at(name);
      const auto& old_children = target->children;
      std::map<std::string, std::shared_ptr<Element>, std::less<>> available;
      for (const auto& child : old_children) {
        available.emplace(child->id, child);
      }
      std::set<std::string, std::less<>> retained;
      std::vector<size_t> missing;
      const auto row_count = Impl::Rows(model, impl_->state.root()).size();
      const auto limit = std::min(
          row_count, first > row_count ? row_count : first + std::min(count, row_count - first));
      for (size_t i = std::min(first, row_count); i < limit; ++i) {
        const auto& metadata = *list->list_items[i].As<Value::Object>();
        const auto& id = *metadata.at("id").As<std::string>();
        retained.insert(id);
        auto found = available.find(id);
        if (found != available.end()) {
          children.push_back(found->second);
        } else {
          missing.push_back(i);
          children.push_back(nullptr);
        }
      }
      // Bound offscreen ownership by actual subtree size, not just the number of cell roots.
      size_t remaining = std::min<size_t>(16, count + 2);
      for (auto it = old_children.begin(); count != 0 && it != old_children.end(); ++it) {
        if (remaining == 0 || retained.size() >= 32) {
          break;
        }
        auto budget = remaining;
        if (!retained.contains((*it)->id) && FitsReuseBudget(**it, budget)) {
          remaining = budget;
          retained.insert((*it)->id);
          children.push_back(*it);
        }
      }
      auto keep = [&](const std::string& id) {
        if (!id.starts_with(name + "/")) {
          return true;
        }
        for (const auto& root : retained) {
          const auto prefix = root.substr(0, root.rfind('/') + 1);
          if (id.starts_with(prefix) || id == prefix.substr(0, prefix.size() - 1)) {
            return true;
          }
        }
        return false;
      };
      candidate.Keep(keep);
      candidate.ids.clear();
      std::function<void(const Element&)> collect = [&](const auto& node) {
        candidate.ids.insert(node.id);
        const auto& subtree = &node == target ? children : node.children;
        for (const auto& child : subtree) {
          if (child) {
            collect(*child);
          }
        }
      };
      collect(*impl_->elements.root());
      for (auto i : missing) {
        children[i - first] = impl_->BuildListCell(name, model, i, impl_->state.root(),
                                                   impl_->definition->bindings, candidate);
      }
      const auto status = impl_->elements.ReplaceChildren(name, children);
      if (!status.ok()) {
        Fail(status.message());
      }
      candidate.ids.clear();
      std::erase_if(impl_->list_windows,
                    [&](const auto& entry) { return !candidate.lists.contains(entry.first); });
      impl_->current = std::move(candidate);
    } catch (...) {
      if (previous) {
        impl_->list_windows[name] = *previous;
      } else {
        impl_->list_windows.erase(name);
      }
      throw;
    }
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal virtual list failure");
  }
}

std::string TemplateAssembler::ApplyListEdit(std::string_view input) {
  try {
    impl_->EditList(ParseInput(input));
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal list edit failure");
  }
}

}  // namespace templatex
