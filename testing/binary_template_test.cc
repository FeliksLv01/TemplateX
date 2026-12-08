#include "core/binary/binary_template.h"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "core/expression/expression_engine.h"
#include "core/renderer/template_assembler.h"

using namespace templatex;
namespace json = templatex_rapidjson;
namespace fs = std::filesystem;

namespace {
std::string Fixture(const char* file) {
  std::ifstream f(fs::path(__FILE__).parent_path().parent_path() / "examples/shared" / file);
  assert(f);
  return {std::istreambuf_iterator<char>(f), {}};
}

std::string Encode(const json::Value& v) {
  json::StringBuffer b;
  json::Writer<json::StringBuffer> w(b);
  v.Accept(w);
  return b.GetString();
}

void Ok(std::string result) {
  if (result != "{}") {
    std::cerr << result << '\n';
  }
  assert(result == "{}");
}

void Ok(Status status) {
  if (!status.ok()) {
    std::cerr << status.message() << '\n';
  }
  assert(status.ok());
}

// Event handles belong to the instance. Compare their sequence numbers after removing the owner.
std::string Snapshot(const std::string& s) {
  static const std::regex handle(R"rx("[0-9]+:([0-9]+)")rx");
  return std::regex_replace(s, handle, "\"event:$1\"");
}

void Compare(TemplateAssembler& a, TemplateAssembler& b) {
  assert(Snapshot(a.RenderTree()) == Snapshot(b.RenderTree()));
  auto measure = [](void*, const char*, float, int, float, int, float* w, float* h) {
    *w = 64;
    *h = 20;
  };
  auto left = a.Render(320, measure);
  auto right = b.Render(320, measure);
  assert(left.find("\"error\":") == std::string::npos && Snapshot(left) == Snapshot(right));
}

void RoundTrip(const std::string& source) {
  json::Document d;
  d.Parse(source.c_str());
  assert(!d.HasParseError());
  auto data = Encode(d["data"]);
  std::string bytes;
  Ok(CompileTemplateToBinary(Encode(d["template"]), &bytes));
  TemplateAssembler a;
  TemplateAssembler b;
  json::Document theme;
  theme.Parse(Fixture("example-theme.json").c_str());
  Ok(a.UpdateTheme(Encode(theme["light"])));
  Ok(b.UpdateTheme(Encode(theme["light"])));
  Ok(a.Load(source, 3));
  auto parses = CompiledExpression::ParseCountForCurrentThread();
  Ok(b.LoadBinary(bytes, data, 3));
  assert(parses == CompiledExpression::ParseCountForCurrentThread());
  Compare(a, b);
  if (const auto* rich = a.FindElement("caption"); rich && rich->type == ComponentType::kRichText) {
    TemplateAssembler observer;
    Ok(observer.Load(source, 3));
    observer.TakeMutations();
    Ok(a.UpdateData(R"({"height":18})"));
    Ok(b.UpdateData(R"({"height":18})"));
    Ok(observer.UpdateData(R"({"height":18})"));
    assert(observer.TakeMutations().empty());
    const auto handle = rich->handle;
    Ok(a.UpdateData(R"({"height":31,"title":"Updated"})"));
    Ok(b.UpdateData(R"({"height":31,"title":"Updated"})"));
    Ok(observer.UpdateData(R"({"height":31,"title":"Updated"})"));
    auto changes = observer.TakeMutations();
    assert(changes.size() == 1 && std::get<SetProperty>(changes.front()).name == "spans");
    assert(a.FindElement("caption")->handle == handle);
    assert(a.UpdateData(R"({"height":"bad"})").find("error") != std::string::npos);
    assert(a.Dispatch("span:caption", R"({"action":"open"})").find("spanPress") !=
           std::string::npos);
    assert(a.Dispatch("span:caption", R"({"action":"missing"})").find("error") !=
           std::string::npos);
    Compare(a, b);
  }
  if (auto* list = a.FindElement("feed"); list && list->virtual_list) {
    Ok(a.SetListWindow("feed", 1, 2));
    Ok(b.SetListWindow("feed", 1, 2));
    Compare(a, b);
  }
  if (a.FindElement("toggle")) {
    for (auto* instance : {&a, &b}) {
      const auto* toggle = instance->FindElement("toggle");
      const auto* slider = instance->FindElement("level");
      const auto* rule = instance->FindElement("rule");
      assert(rule->layout.height == 2 && !rule->layout.width);
      assert(toggle->type == ComponentType::kSwitch && slider->Controls().step == 0.25);
      assert(slider->Controls().active_track_color == "#008866");
      assert(instance->Dispatch(slider->Controls().change_end_action, R"({"value":0})") != "{}");
      assert(instance->Dispatch(toggle->change_action, R"({"checked":1})").find("error") !=
             std::string::npos);
      std::string host;
      Ok(instance->Dispatch(toggle->change_action, R"({"checked":true})", &host));
      assert(host.find("soundChanged") != std::string::npos && toggle->checked &&
             !slider->disabled);
      assert(instance->Dispatch(slider->change_action, R"({"value":"0.5"})").find("error") !=
             std::string::npos);
      Ok(instance->Dispatch(slider->change_action, R"({"value":0.5})"));
      Ok(instance->Dispatch(slider->Controls().change_end_action, R"({"value":0.5})"));
      assert(slider->Controls().value == 0.5 &&
             instance->FindElement("result")->text == "Finished: 0.5");
      Ok(instance->UpdateData(R"({"axis":"vertical"})"));
      assert(rule->layout.width == 2 && !rule->layout.height);
      assert(instance->UpdateData(R"({"axis":"invalid"})").find("error") != std::string::npos);
    }
    Compare(a, b);
  }
  if (auto* press = a.FindElement("inner-button")) {
    Ok(a.Dispatch(press->action));
    Ok(b.Dispatch(b.FindElement("inner-button")->action));
    Compare(a, b);
  }
}

void RegisteredComponentAndRollback() {
  const std::string definition =
      R"({"root":{"id":"badge","type":"Badge","props":{"caption":"${data.title}"},"style":{"height":24,"opacity":1}}})";
  const std::string data = R"({"title":"Ready"})";
  const std::string manifest = R"({"name":"Badge","props":{"caption":"string"}})";
  std::string bytes;
  Ok(CompileTemplateToBinary(definition, &bytes));
  TemplateAssembler json_instance;
  TemplateAssembler binary_instance;
  Ok(json_instance.RegisterComponent(manifest));
  Ok(binary_instance.RegisterComponent(manifest));
  Ok(json_instance.Load("{\"template\":" + definition + ",\"data\":" + data + "}"));
  Ok(binary_instance.LoadBinary(bytes, data));
  Compare(json_instance, binary_instance);
  auto* identity = binary_instance.FindElement("badge");
  assert(identity);
  // The caller may discard its input immediately, including during a failed replacement.
  bytes.clear();
  bytes.shrink_to_fit();
  assert(binary_instance.LoadBinary(bytes, data) != "{}");
  assert(binary_instance.FindElement("badge") == identity);
  const auto parses = CompiledExpression::ParseCountForCurrentThread();
  Ok(binary_instance.UpdateData(R"({"title":"Changed"})"));
  Ok(json_instance.UpdateData(R"({"title":"Changed"})"));
  Compare(json_instance, binary_instance);
  assert(parses == CompiledExpression::ParseCountForCurrentThread());
}

uint32_t Get(const std::string& s, size_t offset) {
  uint32_t value = 0;
  for (unsigned i = 0; i < 4; ++i) {
    value |= uint32_t(static_cast<unsigned char>(s.at(offset + i))) << (8 * i);
  }
  return value;
}

void Put(std::string& s, size_t offset, uint32_t value) {
  for (unsigned i = 0; i < 4; ++i) {
    s.at(offset + i) = static_cast<char>(value >> (8 * i));
  }
}

size_t Section(const std::string& s, int tag) {
  for (size_t i = 0; i < static_cast<unsigned char>(s[16]); ++i) {
    if (s[17 + 9 * i] == tag) {
      return Get(s, 18 + 9 * i);
    }
  }
  std::abort();
}

void Corruption(const std::string& bytes) {
  for (size_t n = 0; n < bytes.size(); ++n) {
    assert(!ValidateBinaryTemplate(std::string_view(bytes).substr(0, n)).ok());
  }
  auto nodes = Section(bytes, 2);
  auto strings = Section(bytes, 1);
  auto bindings = Section(bytes, 4);
  for (auto offset : {size_t(0), size_t(4), size_t(8), size_t(12), size_t(18), size_t(22), nodes,
                      nodes + 4, strings + 4, bindings + 4}) {
    auto bad = bytes;
    Put(bad, offset, UINT32_MAX);
    assert(!ValidateBinaryTemplate(bad).ok());
  }
  auto bad = bytes;
  auto opcode = Section(bytes, 5);
  while (static_cast<unsigned char>(bad.at(opcode++)) >= 128) {
  }
  bad.at(opcode) = static_cast<char>(0x7f);
  assert(!ValidateBinaryTemplate(bad).ok());
  bad = bytes;
  auto utf8 = strings + 8 + 4 * Get(bytes, strings);
  bad.at(utf8) = static_cast<char>(0xff);
  assert(!ValidateBinaryTemplate(bad).ok());
  bad = bytes;
  Put(bad, nodes + 8, 0);
  assert(!ValidateBinaryTemplate(bad).ok());
  // Add a future section between the directory and payload.
  auto future = bytes;
  auto count = static_cast<unsigned char>(future[16]);
  auto dir_end = 17 + count * 9;
  future.insert(dir_end, 9, '\0');
  future[16]++;
  for (unsigned i = 0; i < count; ++i) {
    Put(future, 18 + i * 9, Get(bytes, 18 + i * 9) + 9);
  }
  future[dir_end] = 99;
  Put(future, dir_end + 1, future.size());
  Put(future, dir_end + 5, 3);
  future.append("new");
  Put(future, 12, future.size());
  Ok(ValidateBinaryTemplate(future));
}

void CompoundBindings() {
  const std::string definition = R"({
    "root":{"type":"Text","id":"label","props":{"text":"${data.title}"},
      "style":{"color":"#ABCDEF"},
      "events":{"press":{"actions":[{"type":"notify","when":"${data.enabled}",
        "params":{"values":["${data.title}",{"escaped":"$${data.title}"}]}}]}}}
  })";
  const std::string data = R"({"title":"first","enabled":true})";
  std::string bytes;
  Ok(CompileTemplateToBinary(definition, &bytes));
  TemplateAssembler from_json, from_binary;
  Ok(from_json.Load("{\"template\":" + definition + ",\"data\":" + data + "}"));
  Ok(from_binary.LoadBinary(bytes, data));
  bytes.assign(bytes.size(), 'x');
  for (auto* assembler : {&from_json, &from_binary}) {
    assert(assembler->BindingEvaluations() == 1);
    Ok(assembler->UpdateData(R"({"title":"second"})"));
    std::string batch;
    Ok(assembler->Dispatch(assembler->FindElement("label")->action, "{}", &batch));
    assert(assembler->BindingEvaluations() == 4);
    json::Document actions;
    actions.Parse(batch.c_str());
    json::Document params;
    params.Parse(actions["actions"][0]["params_json"].GetString());
    assert(params["values"][0] == "second");
    assert(params["values"][1]["escaped"] == "${data.title}");
  }
  Compare(from_json, from_binary);
}

void CompoundBudget() {
  // This fixture has just one constant in the final section. Extend that
  // constant without changing the prototype or any property record.
  std::string bytes;
  Ok(CompileTemplateToBinary(R"({"root":{"type":"List","id":"l","props":{"items":[]}}})", &bytes));
  auto offset = Section(bytes, 9);
  assert(offset + 2 == bytes.size());
  auto check = [&](std::string constant, bool valid) {
    auto packet = bytes.substr(0, offset) + constant;
    for (size_t i = 0; i < static_cast<unsigned char>(packet[16]); ++i) {
      if (packet[17 + 9 * i] == 9) {
        Put(packet, 22 + 9 * i, constant.size());
      }
    }
    Put(packet, 12, packet.size());
    assert(ValidateBinaryTemplate(packet).ok() == valid);
  };
  constexpr char array_tag = 6;
  std::string nested;
  // The property value starts at depth 3 (template.root.props.items).
  for (size_t i = 0; i < 29; ++i) {
    nested.append({array_tag, 1});
  }
  check(nested + std::string({array_tag, 0}), true);
  check(nested + std::string({array_tag, 1, array_tag, 0}), false);
  for (size_t count : {9994, 9995}) {
    // Definition, prototype, id, type, props and array account for six values.
    std::string flat{array_tag, static_cast<char>(128 | (count & 127)),
                     static_cast<char>(count >> 7)};
    flat.append(count * 2, '\0');  // Null tags with zero payloads.
    check(std::move(flat), count == 9994);
  }
}

void Cache(const std::string& source, const std::string& bytes) {
  auto path = fs::current_path() /
              ("binary-cache-" +
               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  std::string cached;
  Ok(CompileTemplateToBinaryCached(source, path.string(), &cached));
  assert(cached == bytes);
  auto parses = CompiledExpression::ParseCountForCurrentThread();
  Ok(CompileTemplateToBinaryCached(source, path.string(), &cached));
  assert(parses == CompiledExpression::ParseCountForCurrentThread());
  auto file = fs::directory_iterator(path)->path();
  for (auto offset : {size_t(8 + 8), size_t(8 + Section(bytes, 2))}) {
    std::fstream f(file, std::ios::binary | std::ios::in | std::ios::out);
    f.seekp(offset);
    f.put('\xff');
    f.close();
    if (offset == 16) {
      // A previously valid cache from another catalog has an intact outer checksum.
      auto stale = bytes;
      stale[8] = static_cast<char>(0xff);
      uint64_t checksum = std::stoull(file.stem().string());
      for (unsigned char c : stale) {
        checksum = (checksum ^ c) * 1099511628211ull;
      }
      std::fstream header(file, std::ios::binary | std::ios::in | std::ios::out);
      for (int i = 0; i < 8; ++i, checksum >>= 8) {
        header.put(static_cast<char>(checksum));
      }
    }
    Ok(CompileTemplateToBinaryCached(source, path.string(), &cached));
    assert(cached == bytes && parses < CompiledExpression::ParseCountForCurrentThread());
    parses = CompiledExpression::ParseCountForCurrentThread();
  }
  fs::remove_all(path);
}
}  // namespace

int main() {
  CompoundBindings();
  CompoundBudget();
  RegisteredComponentAndRollback();
  for (auto file : {"controls.json", "rich-text.json", "card.json", "nested-events.json",
                    "theme.json", "typed-list.json", "virtual-list.json", "rounded-card.json",
                    "shadow-layers.json", "border-radius.json"}) {
    RoundTrip(Fixture(file));
  }
  RoundTrip(
      R"({"template":{"root":{"id":"label","type":"Text","props":{"text":"${data.ok ? (data.user?.name ?? 'none') : 'off'}"},"style":{"opacity":1}}},"data":{"ok":true,"user":null}})");
  RoundTrip(
      R"({"template":{"root":{"id":"root","type":"View","events":{"press":{"capture":{"action":"set","params":{"v":true}}}}}},"data":{}})");
  auto source = Fixture("card.json");
  json::Document d;
  d.Parse(source.c_str());
  json::StringBuffer pretty;
  json::PrettyWriter<json::StringBuffer> w(pretty);
  w.SetIndent(' ', 2);
  d["template"].Accept(w);
  std::string def = pretty.GetString();
  std::string bytes;
  Ok(CompileTemplateToBinary(def, &bytes));
  assert(bytes.size() < def.size() * 0.8);
  Corruption(bytes);
  Cache(def, bytes);
  auto data = Encode(d["data"]);
  const auto envelope = "{\"template\":" + def + ",\"data\":" + data + "}";
  auto bench = [&](bool binary) {
    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 80; ++i) {
      TemplateAssembler a;
      Ok(binary ? a.LoadBinary(bytes, data) : a.Load(envelope));
    }
    return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start)
               .count() /
           80;
  };
  std::cout << "Card template " << def.size() << " JSON bytes, " << bytes.size()
            << " TXB bytes; average load (us): JSON " << bench(false) << ", TXB " << bench(true)
            << "\n";
}
