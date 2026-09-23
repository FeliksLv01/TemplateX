#include "core/state/state_store.h"
#include "core/binding/dependency_index.h"
#include "core/document/document.h"

#include <cassert>
#include <limits>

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
  assert(!store.Replace(Value(Value::Object{{"a", Value(std::numeric_limits<double>::infinity())}})).ok());
  assert(store.root() == stable && store.revision() == revision);
  candidate = Value(std::string("unchanged"));
  assert(!store.PreparePatch(Value(), &candidate).ok());
  assert(candidate == Value(std::string("unchanged")));
  assert(!store.PreparePatch(Value(Value::Object{}), nullptr).ok());
  assert(store.Replace(Value(Value::Object{{"large", Value(Value::Array(6000))}})).ok());
  assert(!store.PreparePatch(Value(Value::Object{{"other", Value(Value::Array(6000))}}), &candidate).ok());
  assert(!store.ReadTopLevel("other"));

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

  TemplateDocument document;
  assert(document.Load(R"({"template":{"root":{"id":"root","type":"Text","props":{"text":"${data.left ? data.a : data.b}"},"style":{"width":"${data.width}"}}},"data":{"left":true,"a":"A","b":"B","width":100}})") == "{}");
  auto before = document.RenderTree();
  // Both bindings are candidates: a valid text update must not leak through
  // when a later property fails validation.
  assert(document.UpdateData(R"({"left":false,"width":"invalid"})") != "{}");
  assert(document.RenderTree() == before);
  assert(document.UpdateData(R"({"a":"AA"})") == "{}");
  assert(document.RenderTree().find("AA") != std::string::npos);
  assert(document.UpdateData(R"({"left":false})") == "{}");
  assert(document.RenderTree().find("\"text\":\"B\"") != std::string::npos);
  assert(document.UpdateData(R"({"a":null})") == "{}");
  assert(document.UpdateData(R"({"b":"BB"})") == "{}");
  assert(document.RenderTree().find("BB") != std::string::npos);
  before = document.RenderTree();
  assert(document.UpdateData(R"({"left":true})") != "{}");
  assert(document.RenderTree() == before);
  assert(document.UpdateData(R"({"left":true,"a":"recovered"})") == "{}");
  assert(document.RenderTree().find("recovered") != std::string::npos);
  before = document.RenderTree();
  assert(document.Load(R"({"template":{"root":{"id":"bad","type":"Text"}},"data":[]})") != "{}");
  assert(document.RenderTree() == before);
}
