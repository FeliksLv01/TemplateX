#include <cassert>
#include <limits>

#include "core/binding/dependency_index.h"
#include "core/renderer/template_assembler.h"
#include "core/state/state_store.h"

using namespace templatex;

int main() {
  StateStore store;
  assert(store.Replace(Value(Value::Object{{"a", Value(1.0)}})).ok());
  auto revision = store.revision();
  Value candidate;
  assert(store.PreparePatch(Value(Value::Object{{"a", Value(2.0)}}), &candidate).ok());
  assert(*store.ReadTopLevel("a") == Value(1.0));
  assert(store.revision() == revision);
  assert(store.Replace(std::move(candidate)).ok());
  assert(*store.ReadTopLevel("a") == Value(2.0));
  auto stable = store.root();
  revision = store.revision();
  assert(!store.Replace(Value(true)).ok());
  assert(!store.Replace(Value(Value::Object{{"a", Value(std::numeric_limits<double>::infinity())}}))
              .ok());
  assert(store.root() == stable && store.revision() == revision);
  candidate = Value(std::string("unchanged"));
  assert(!store.PreparePatch(Value(), &candidate).ok());
  assert(candidate == Value(std::string("unchanged")));
  assert(!store.PreparePatch(Value(Value::Object{}), nullptr).ok());
  assert(store.Replace(Value(Value::Object{{"large", Value(Value::Array(6000))}})).ok());
  assert(!store.PreparePatch(Value(Value::Object{{"other", Value(Value::Array(6000))}}), &candidate)
              .ok());
  assert(!store.ReadTopLevel("other"));
  Value nested(Value::Object{{"items", Value(Value::Array{Value(1.0), Value(2.0)})}});
  Value shared = nested;
  assert(&shared.storage() == &nested.storage());
  Value shared_text(std::string("unchanged"));
  Value copied_text = shared_text;
  assert(&copied_text.storage() == &shared_text.storage());
  assert(Value::Clone(shared_text) == shared_text);
  Value shallow = Value::ShallowCopy(nested);
  Value deep = Value::Clone(nested);
  assert(shallow == nested && deep == nested && &shallow.storage() != &nested.storage());
  assert(&std::get<Value::Object>(shallow.storage()).at("items").storage() ==
         &std::get<Value::Object>(nested.storage()).at("items").storage());
  assert(&std::get<Value::Object>(deep.storage()).at("items").storage() !=
         &std::get<Value::Object>(nested.storage()).at("items").storage());
  assert(store.Replace(Value(Value::Object{{"nested", nested}})).ok());
  const auto* original_child = store.ReadTopLevel("nested");
  assert(original_child && &original_child->storage() == &nested.storage());
  assert(store.PreparePatch(Value(Value::Object{{"other", Value(true)}}), &candidate).ok());
  const auto& patched = std::get<Value::Object>(candidate.storage());
  assert(&patched.at("nested").storage() == &nested.storage());
  assert(!store.ReadTopLevel("other"));
  assert(store.Replace(std::move(candidate)).ok());
  assert(*store.ReadTopLevel("nested") == nested && *store.ReadTopLevel("other") == Value(true));

  StateStore keyed;
  auto row = [](std::string key, double value) {
    return Value(Value::Object{{"key", Value(std::move(key))}, {"value", Value(value)}});
  };
  assert(
      keyed.Replace(Value(Value::Object{{"rows", Value(Value::Array{row("a", 1), row("b", 2)})}}))
          .ok());
  const auto* array_storage = &keyed.ReadTopLevel("rows")->storage();
  auto commit = [](size_t, const Value&) { return Status::Ok(); };
  assert(keyed.EditRow("rows", "a", row("a", 3), false, {}, commit).ok());
  assert(&keyed.ReadTopLevel("rows")->storage() == array_storage);
  auto snapshot = keyed.root();
  auto last_revision = keyed.revision();
  assert(!keyed
              .EditRow("rows", "c", row("c", 4), true, "a",
                       [](size_t index, const Value&) {
                         assert(index == 0);
                         return Status::InvalidArgument("invalid binding");
                       })
              .ok());
  assert(keyed.root() == snapshot && keyed.revision() == last_revision);
  assert(keyed.EditRow("rows", "c", row("c", 4), true, "a", commit).ok());
  assert(keyed
             .EditRow("rows", "b", row("b", 5), false, {},
                      [](size_t index, const Value& old) {
                        assert(index == 2 &&
                               std::get<Value::Object>(old.storage()).at("value") == Value(2.0));
                        return Status::Ok();
                      })
             .ok());
  assert(std::get<Value::Array>(std::get<Value::Object>(snapshot.storage()).at("rows").storage())
             .size() == 2);

  DependencyIndex index;
  index.Replace(0, {"/data/a/name"});
  index.Replace(1, {"/data/ab"});
  index.Replace(2, {"/data/a"});
  index.Replace(3, {"/data/a~1b"});
  assert(index.ConsumersFor("/data/a") == (std::set<size_t>{0, 2}));
  assert(index.ConsumersFor("/data/a/name") == (std::set<size_t>{0, 2}));
  assert(index.ConsumersFor("/data/a~1b") == (std::set<size_t>{3}));
  assert(index.ConsumersFor("") == (std::set<size_t>{0, 1, 2, 3}));
  index.Replace(0, {"/data/c"});
  index.Remove(2);
  index.Remove(2);
  assert(index.ConsumersFor("/data/a").empty());
  assert(index.ConsumersFor("/data/c") == (std::set<size_t>{0}));
  index.Replace(0, {});
  assert(index.ConsumersFor("/data/c").empty());

  TemplateAssembler instance;
  assert(
      instance.Load(
          R"({"template":{"root":{"id":"root","type":"Text","props":{"text":"${data.left ? data.a : data.b}"},"style":{"width":"${data.width}"}}},"data":{"left":true,"a":"A","b":"B","width":100}})") ==
      "{}");
  auto before = instance.RenderTree();
  // Both bindings are candidates: a valid text update must not leak through
  // when a later property fails validation.
  assert(instance.UpdateData(R"({"left":false,"width":"invalid"})") != "{}");
  assert(instance.RenderTree() == before);
  assert(instance.UpdateData(R"({"a":"AA"})") == "{}");
  assert(instance.RenderTree().find("AA") != std::string::npos);
  assert(instance.UpdateData(R"({"left":false})") == "{}");
  assert(instance.RenderTree().find("\"text\":\"B\"") != std::string::npos);
  assert(instance.UpdateData(R"({"a":null})") == "{}");
  assert(instance.UpdateData(R"({"b":"BB"})") == "{}");
  assert(instance.RenderTree().find("BB") != std::string::npos);
  before = instance.RenderTree();
  assert(instance.UpdateData(R"({"left":true})") != "{}");
  assert(instance.RenderTree() == before);
  assert(instance.UpdateData(R"({"left":true,"a":"recovered"})") == "{}");
  assert(instance.RenderTree().find("recovered") != std::string::npos);
  before = instance.RenderTree();
  assert(instance.Load(R"({"template":{"root":{"id":"bad","type":"Text"}},"data":[]})") != "{}");
  assert(instance.RenderTree() == before);
}
