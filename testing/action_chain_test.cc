#include <cassert>
#include <string>

#include <rapidjson/document.h>

#include "core/binary/binary_template.h"
#include "core/renderer/template_assembler.h"

namespace {
using templatex::TemplateAssembler;
namespace json = templatex_rapidjson;

constexpr auto definition = R"({
  "components":{"RowCell":{"root":{"id":"button","type":"Button","props":{"text":"${item.title}"},
    "events":{
      "press":{"actions":[{"type":"inspect","params":{"title":"${item.title}","index":"${index}"}}]},
      "longPress":{"stopPropagation":true,"actions":[
        {"type":"setState","params":{"selected":"${item.title}"}},
        {"type":"skip","when":false,"params":{"unused":"${event.payload.missing}"}},
        {"type":"track","when":"${data.selected == item.title}","params":{"title":"${data.selected}","index":"${index}"}},
        {"type":"editList","params":{"field":"rows","replace":{"key":"a","type":"row","title":"Edited"}}},
        {"type":"menu","params":{"title":"${item.title}","index":"${index}","payload":"${event.payload}"}}
      ]}
    }}}},
  "root":{"id":"feed","type":"List","props":{"items":"${data.rows}"},"style":{"height":200},
    "events":{"press":{"actions":[{"type":"bubble","params":{"phase":"${event.phase}"}}]},
              "longPress":{"actions":[{"type":"unexpected"}],"capture":{"actions":[{"type":"capture"}]}}},
    "cells":{"row":{"component":"RowCell"}}}
})";
constexpr auto data = R"({"rows":[{"key":"a","type":"row","title":"Old"}]})";
constexpr auto id = "feed/a/row/cell/button";

std::string Exercise(TemplateAssembler& instance) {
  assert(instance.SetListWindow("feed", 0, 3) == "{}");
  auto press = instance.FindElement(id)->action;
  std::string hold = instance.FindElement(id)->long_press_action;
  assert(
      instance.ApplyListEdit(
          R"({"field":"rows","insert":{"key":"b","type":"row","title":"First"},"before":"a"})") ==
      "{}");
  assert(instance.ApplyListEdit(
             R"({"field":"rows","replace":{"key":"a","type":"row","title":"New"}})") == "{}");
  auto tap_result = instance.Dispatch(press);
  json::Document tap;
  tap.Parse(tap_result.c_str());
  assert(tap.HasMember("actions"));
  const auto& taps = tap["actions"];
  assert(taps.Size() == 2 && taps[0]["type"] == "inspect" && taps[1]["type"] == "bubble");
  json::Document params;
  params.Parse(taps[0]["params_json"].GetString());
  assert(params["title"] == "New" && params["index"].GetDouble() == 1);
  params.Parse(taps[1]["params_json"].GetString());
  assert(params["phase"] == "bubble");
  auto hold_result = instance.Dispatch(hold, R"({"source":"touch"})");
  json::Document result;
  result.Parse(hold_result.c_str());
  assert(result.HasMember("actions"));
  const auto& records = result["actions"];
  assert(records.Size() == 3 && records[0]["type"] == "capture" && records[1]["type"] == "track" &&
         records[2]["type"] == "menu");
  for (auto& record : records.GetArray()) {
    assert(record["target_id"] == id && record["event_type"] == "longPress");
  }
  params.Parse(records[1]["params_json"].GetString());
  assert(params["title"] == "New" && params["index"].GetDouble() == 1);
  params.Parse(records[2]["params_json"].GetString());
  assert(params["title"] == "Edited" && params["index"].GetDouble() == 1 &&
         params["payload"]["source"] == "touch");
  assert(instance.FindElement(id)->text == "Edited");
  return tap_result + hold_result;
}
void RemovingTargetKeepsDispatchAlive() {
  TemplateAssembler instance;
  assert(instance.Load(
             R"({"template":{"root":{"id":"rows","type":"List","props":{"items":"${data.rows}"},
    "template":{"id":"row","type":"View","events":{"longPress":{"actions":[
      {"type":"setState","params":{"rows":[]}},{"type":"afterRemoval","params":{"id":"${event.target}"}}
    ]}}}}},"data":{"rows":[{"id":"a"}]}})") == "{}");
  const auto handle = std::string(instance.FindElement("rows/a/row")->long_press_action);
  assert(instance.RenderTree().find("\"longPressAction\":\"" + handle + "\"") != std::string::npos);
  auto response = instance.Dispatch(handle);
  assert(!instance.FindElement("rows/a/row"));
  json::Document batch;
  batch.Parse(response.c_str());
  assert(batch.HasMember("actions") && batch["actions"].Size() == 1);
  assert(batch["actions"][0]["type"] == "afterRemoval");
  assert(instance.Dispatch(handle).find("\"error\"") != std::string::npos);
}
}  // namespace

int main() {
  RemovingTargetKeepsDispatchAlive();
  std::string bytes;
  assert(templatex::CompileTemplateToBinary(definition, &bytes).ok());
  TemplateAssembler source;
  TemplateAssembler binary;
  assert(source.Load(std::string("{\"template\":") + definition + ",\"data\":" + data + "}") ==
         "{}");
  assert(binary.LoadBinary(bytes, data) == "{}");
  assert(Exercise(source) == Exercise(binary));
}
