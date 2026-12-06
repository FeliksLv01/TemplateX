#include <cassert>
#include <string>

#include "core/renderer/template_assembler.h"

using templatex::TemplateAssembler;

int main() {
  TemplateAssembler card;
  const char* input =
      R"({"template":{"root":{"id":"card","type":"Card","events":{"press":{"action":"set","params":{"opened":"${event.target}","phase":"${event.phase}"},"capture":{"action":"set","params":{"captured":"${event.currentTarget}"}}}},"children":[{"id":"column","type":"Column","children":[{"id":"title","type":"Text","props":{"text":"Title"},"events":{"press":{"action":"set","params":{"selected":"title"}}}},{"id":"image","type":"Image","props":{"url":"https://example.com/a.png"},"style":{"width":40,"height":40},"events":{"press":{"action":"set","params":{"selected":"image"}}}},{"id":"button","type":"Button","props":{"text":"Open"},"events":{"press":{"action":"set","params":{"selected":"button","before":"${data.selected}"},"stopPropagation":true}}}]}]}},"data":{"selected":"none"}})";
  assert(card.Load(input) == "{}");
  auto button = card.FindElement("button")->action;
  auto title = card.FindElement("title")->action;
  auto image = card.FindElement("image")->action;
  auto container = card.FindElement("card")->action;
  assert(!button.empty() && !title.empty() && !image.empty() && !container.empty());
  assert(card.Dispatch(title) == "{}");
  auto tree = card.RenderTree();
  assert(tree.find("\"opened\":\"title\"") ==
         std::string::npos);  // Data is not part of the render tree.
  assert(card.Dispatch(image) == "{}");
  assert(card.Dispatch(button) == "{}");
  // Button's stopPropagation prevents the card's bubble action. Capture still ran.
  assert(card.Dispatch(container) == "{}");
  assert(card.UpdateData(R"({"selected":"fresh"})") == "{}");
  assert(card.Dispatch(button) == "{}");
  auto handle = card.FindElement("button")->action;
  assert(handle == button);
  assert(card.Load(R"({"template":{"root":{"id":"root","type":"View"}},"data":{}})") == "{}");
  assert(card.Dispatch(button) != "{}");

  TemplateAssembler rejected;
  assert(
      rejected.Load(
          R"({"template":{"root":{"id":"x","type":"View","events":{"madeUp":{"action":"set","params":{}}}}},"data":{}})") !=
      "{}");
  assert(
      rejected.Load(
          R"({"template":{"root":{"id":"x","type":"Text","events":{"press":{"action":"set","params":{},"stopPropagation":"yes"}}}},"data":{}})") !=
      "{}");

  TemplateAssembler propagation;
  assert(propagation.Load(R"({
    "template":{"root":{"id":"root","type":"View","events":{"press":{
      "action":"set","params":{"bubble":"${event.phase}","value":"parent"},
      "capture":{"action":"set","params":{"capture":"${event.phase}","current":"${event.currentTarget}"}}
    }},"children":[
      {"id":"child","type":"Button","props":{"text":"Click"},"events":{"press":{
        "action":"set","params":{"target":"${event.phase}","before":"${data.value}","value":"child"}
      }}},
      {"id":"captureText","type":"Text","props":{"text":"${data.capture}"}},
      {"id":"targetText","type":"Text","props":{"text":"${data.target}"}},
      {"id":"bubbleText","type":"Text","props":{"text":"${data.bubble}"}},
      {"id":"beforeText","type":"Text","props":{"text":"${data.before}"}},
      {"id":"valueText","type":"Text","props":{"text":"${data.value}"}}
    ]}},"data":{"capture":"","target":"","bubble":"","before":"","value":"old"}
  })") == "{}");
  assert(propagation.Dispatch(propagation.FindElement("child")->action) == "{}");
  auto output = propagation.RenderTree();
  assert(output.find("\"text\":\"capture\"") != std::string::npos);
  assert(output.find("\"text\":\"target\"") != std::string::npos);
  assert(output.find("\"text\":\"bubble\"") != std::string::npos);
  assert(output.find("\"text\":\"old\"") != std::string::npos);
  assert(output.find("\"text\":\"parent\"") != std::string::npos);

  TemplateAssembler intercepted;
  assert(
      intercepted.Load(
          R"({"template":{"root":{"id":"card","type":"View","events":{"press":{"action":"set","params":{"opened":"true"}}},"children":[{"id":"button","type":"Button","props":{"text":"Action"},"events":{"press":{"action":"set","params":{"acted":"true"},"stopPropagation":true}}},{"id":"opened","type":"Text","props":{"text":"${data.opened}"}},{"id":"acted","type":"Text","props":{"text":"${data.acted}"}}]}},"data":{"opened":"false","acted":"false"}})") ==
      "{}");
  assert(intercepted.Dispatch(intercepted.FindElement("button")->action) == "{}");
  output = intercepted.RenderTree();
  assert(output.find("\"id\":\"opened\",\"type\":\"Text\",\"text\":\"false\"") !=
         std::string::npos);
  assert(output.find("\"id\":\"acted\",\"type\":\"Text\",\"text\":\"true\"") != std::string::npos);
  assert(intercepted.Dispatch(intercepted.FindElement("card")->action) == "{}");
  output = intercepted.RenderTree();
  assert(output.find("\"id\":\"opened\",\"type\":\"Text\",\"text\":\"true\"") != std::string::npos);

  // One physical target is dispatched once. The Core walks only that target's
  // ancestor chain; a sibling card must never observe the event.
  TemplateAssembler nested;
  assert(
      nested.Load(
          R"({"template":{"root":{"id":"root","type":"View","events":{"press":{"action":"set","params":{"rootCount":"${data.rootCount + 1}"},"capture":{"action":"set","params":{"rootCapture":"${data.rootCapture + 1}"}}}},"children":[
    {"id":"first","type":"View","events":{"press":{"action":"set","params":{"firstCount":"${data.firstCount + 1}"},"capture":{"action":"set","params":{"firstCapture":"${data.firstCapture + 1}"}}}},"children":[
      {"id":"middle","type":"View","events":{"press":{"action":"set","params":{"middleCount":"${data.middleCount + 1}"}}},"children":[
        {"id":"inner","type":"Button","props":{"text":"Inner"},"events":{"press":{"action":"set","params":{"innerCount":"${data.innerCount + 1}","targetID":"${event.target}"},"stopPropagation":true}}}
      ]}
    ]},
    {"id":"second","type":"View","events":{"press":{"action":"set","params":{"secondCount":"${data.secondCount + 1}"}}}},
    {"id":"rootLabel","type":"Text","props":{"text":"${data.rootCount == 0 ? '0' : data.rootCount == 1 ? '1' : data.rootCount == 2 ? '2' : '3'}"}},
    {"id":"rootCaptureLabel","type":"Text","props":{"text":"${data.rootCapture == 0 ? '0' : data.rootCapture == 1 ? '1' : data.rootCapture == 2 ? '2' : '3'}"}},
    {"id":"firstLabel","type":"Text","props":{"text":"${data.firstCount == 0 ? '0' : data.firstCount == 1 ? '1' : data.firstCount == 2 ? '2' : '3'}"}},
    {"id":"firstCaptureLabel","type":"Text","props":{"text":"${data.firstCapture == 0 ? '0' : data.firstCapture == 1 ? '1' : data.firstCapture == 2 ? '2' : '3'}"}},
    {"id":"middleLabel","type":"Text","props":{"text":"${data.middleCount == 0 ? '0' : data.middleCount == 1 ? '1' : data.middleCount == 2 ? '2' : '3'}"}},
    {"id":"innerLabel","type":"Text","props":{"text":"${data.innerCount == 0 ? '0' : data.innerCount == 1 ? '1' : data.innerCount == 2 ? '2' : '3'}"}},
    {"id":"secondLabel","type":"Text","props":{"text":"${data.secondCount == 0 ? '0' : data.secondCount == 1 ? '1' : data.secondCount == 2 ? '2' : '3'}"}},
    {"id":"targetLabel","type":"Text","props":{"text":"${data.targetID}"}}
  ]}},"data":{"rootCount":0,"rootCapture":0,"firstCount":0,"firstCapture":0,"middleCount":0,"innerCount":0,"secondCount":0,"targetID":""}})") ==
      "{}");
  auto label = [&](const char* id) { return nested.FindElement(id)->text; };
  assert(nested.Dispatch(nested.FindElement("inner")->action) == "{}");
  assert(label("rootCaptureLabel") == "1" && label("firstCaptureLabel") == "1");
  assert(label("innerLabel") == "1" && label("targetLabel") == "inner");
  assert(label("rootLabel") == "0" && label("firstLabel") == "0" && label("middleLabel") == "0" &&
         label("secondLabel") == "0");
  assert(nested.Dispatch(nested.FindElement("second")->action) == "{}");
  assert(label("rootCaptureLabel") == "2" && label("rootLabel") == "1" &&
         label("secondLabel") == "1");
  assert(label("firstCaptureLabel") == "1" && label("firstLabel") == "0" &&
         label("middleLabel") == "0" && label("innerLabel") == "1");
  assert(nested.Dispatch(nested.FindElement("middle")->action) == "{}");
  assert(label("rootCaptureLabel") == "3" && label("firstCaptureLabel") == "2");
  assert(label("rootLabel") == "2" && label("firstLabel") == "1" && label("middleLabel") == "1");
  assert(label("secondLabel") == "1" && label("innerLabel") == "1" &&
         label("targetLabel") == "inner");

  TemplateAssembler image_events;
  assert(
      image_events.Load(
          R"({"template":{"root":{"id":"page","type":"View","children":[{"id":"image","type":"Image","props":{"src":"https://example.com/a.png"},"style":{"width":40,"height":40},"events":{"load":{"action":"set","params":{"status":"${event.type}","lastURL":"${event.payload.url}"}},"error":{"action":"set","params":{"status":"${event.type}","lastURL":"${event.payload.url}"}}}},{"id":"status","type":"Text","props":{"text":"${data.status}"}},{"id":"lastURL","type":"Text","props":{"text":"${data.lastURL}"}}]}},"data":{"status":"idle","lastURL":""}})") ==
      "{}");
  auto* image_node = image_events.FindElement("image");
  assert(image_node && !image_node->load_action.empty() && !image_node->error_action.empty());
  assert(image_events.Dispatch(image_node->load_action, R"({"url":"https://example.com/a.png"})") ==
         "{}");
  assert(image_events.FindElement("status")->text == "load");
  assert(image_events.FindElement("lastURL")->text == "https://example.com/a.png");
  auto stale_load = image_node->load_action;
  assert(image_events.Dispatch(image_node->error_action,
                               R"({"url":"https://example.com/b.png"})") == "{}");
  assert(image_events.FindElement("status")->text == "error");
  assert(image_events.FindElement("lastURL")->text == "https://example.com/b.png");
  assert(image_events.Load(R"({"template":{"root":{"id":"root","type":"View"}},"data":{}})") ==
         "{}");
  assert(image_events.Dispatch(stale_load) != "{}");
  assert(
      rejected.Load(
          R"({"template":{"root":{"id":"view","type":"View","events":{"load":{"action":"set","params":{}}}}},"data":{}})") !=
      "{}");
}
