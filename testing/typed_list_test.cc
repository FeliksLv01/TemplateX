#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "core/document/document.h"

int main() {
  const auto fixture = std::filesystem::path(__FILE__).parent_path().parent_path() /
                       "examples/shared/typed-list.json";
  std::ifstream input(fixture);
  assert(input.good());
  const std::string source(std::istreambuf_iterator<char>{input}, {});
  templatex::TemplateDocument document;
  assert(document.Load(source) == "{}");
  assert(document.FindElement("feed") && !document.FindElement("feed/a/title/cell/root"));
  assert(document.RenderTree().find("listItems") != std::string::npos);
  assert(document.SetListWindow("feed", 0, 3) == "{}");
  auto* first = document.FindElement("feed/a/title/cell/root");
  auto* note = document.FindElement("feed/b/note/cell/root");
  assert(first && note && document.FindElement("feed/c/title/cell/root"));
  assert(document.RenderTree().find("First title") != std::string::npos);
  document.TakeMutations();

  assert(
      document.UpdateData(
          R"({"rows":[{"key":"c","type":"title","title":"Second title"},{"key":"a","type":"title","title":"Updated title"},{"key":"b","type":"note","note":"A reusable note"}]})") ==
      "{}");
  assert(document.FindElement("feed/a/title/cell/root") == first);
  assert(document.FindElement("feed/b/note/cell/root") == note);
  assert(document.RenderTree().find("Updated title") != std::string::npos);
  assert(!document.TakeMutations().empty());

  const auto stable = document.RenderTree();
  assert(
      document
          .UpdateData(
              R"({"rows":[{"key":"a","type":"title","title":"One"},{"key":"a","type":"note","note":"Two"}]})")
          .find("duplicate list item key") != std::string::npos);
  assert(document.RenderTree() == stable);
  assert(document.UpdateData(R"({"rows":[{"key":"a","type":"missing","title":"One"}]})")
             .find("unknown list cell type") != std::string::npos);
  assert(document.RenderTree() == stable);
  assert(document.UpdateData(R"({"rows":[{"key":"a","type":"title","title":7}]})")
             .find("must be string") != std::string::npos);
  assert(document.RenderTree() == stable);

  assert(document.UpdateData(R"({"rows":[{"key":"a","type":"note","note":"Changed shape"}]})") ==
         "{}");
  assert(!document.FindElement("feed/a/title/cell/root"));
  assert(document.FindElement("feed/a/note/cell/root"));
  assert(document.RenderTree().find("Changed shape") != std::string::npos);

  templatex::TemplateDocument large;
  std::string rows;
  for (int i = 0; i < 500; ++i) {
    if (i) rows += ',';
    rows += "{\"key\":\"" + std::to_string(i) + "\",\"type\":\"title\",\"title\":\"Row " +
            std::to_string(i) + "\"}";
  }
  auto expanded = source;
  auto begin = expanded.find("\"rows\": [");
  assert(begin != std::string::npos);
  auto start = expanded.find('[', begin);
  auto end = expanded.find(']', start);
  expanded.replace(start + 1, end - start - 1, rows);
  assert(large.Load(expanded) == "{}");
  assert(large.NodeStatistics().created - large.NodeStatistics().removed <= 2);
  assert(large.SetListWindow("feed", 240, 16) == "{}");
  assert(large.FindElement("feed/240/title/cell/root"));
  assert(!large.FindElement("feed/239/title/cell/root"));
  assert(!large.FindElement("feed/256/title/cell/root"));
  assert(large.NodeStatistics().created - large.NodeStatistics().removed <= 18);
  assert(large.SetListWindow("feed", 300, 16) == "{}");
  assert(!large.FindElement("feed/240/title/cell/root"));
  assert(large.FindElement("feed/300/title/cell/root"));
  assert(large.NodeStatistics().created - large.NodeStatistics().removed <= 18);

  auto load_fixture = [](const char* name) {
    const auto path =
        std::filesystem::path(__FILE__).parent_path().parent_path() / "examples/shared" / name;
    std::ifstream file(path);
    assert(file.good());
    return std::string(std::istreambuf_iterator<char>{file}, {});
  };
  templatex::TemplateDocument rich;
  assert(rich.Load(load_fixture("rich-list.json")) == "{}");
  const auto rich_result = rich.SetListWindow("feed", 0, 16);
  if (rich_result != "{}") std::cerr << rich_result << '\n';
  assert(rich_result == "{}");
  assert(rich.FindElement("feed/0/photo/cell/title"));
  assert(rich.FindElement("feed/0/photo/cell/image"));
  auto* tap = rich.FindElement("feed/0/photo/cell/tap");
  assert(tap && !tap->action.empty());
  const auto dispatch_result = rich.Dispatch(tap->action);
  if (dispatch_result != "{}") std::cerr << dispatch_result << '\n';
  assert(dispatch_result == "{}");
  assert(rich.RenderTree().find("已选行：0") != std::string::npos);
  assert(rich.SetListWindow("feed", 16, 8) == "{}");
  assert(!rich.FindElement("feed/0/photo/cell/root"));
  assert(rich.FindElement("feed/22/photo/cell/image"));

  templatex::TemplateDocument horizontal;
  const auto horizontal_source = load_fixture("horizontal-list.json");
  assert(horizontal.Load(horizontal_source) == "{}");
  auto* horizontal_list = horizontal.FindElement("feed");
  assert(horizontal_list && horizontal_list->list_orientation == "horizontal");
  assert(horizontal_list->layout.flex_direction == templatex::FlexDirection::kRow);
  assert(horizontal.SetListWindow("feed", 0, 16) == "{}");
  horizontal.TakeMutations();
  assert(horizontal.SetListWindow("feed", 8, 16) == "{}");
  assert(horizontal.FindElement("feed/23/photo/cell/image"));
  const auto overlap_mutations = horizontal.TakeMutations();
  for (const auto& mutation : overlap_mutations) {
    if (const auto* removed = std::get_if<templatex::RemoveChild>(&mutation))
      assert(removed->child.find("feed/8/photo/cell/") != 0);
    if (const auto* deleted = std::get_if<templatex::DeleteNode>(&mutation))
      assert(deleted->id.find("feed/8/photo/cell/") != 0);
  }
  const auto unchanged = horizontal.RenderTree();
  auto invalid = horizontal_source;
  auto position = invalid.find("\"horizontal\"");
  assert(position != std::string::npos);
  invalid.replace(position, sizeof("\"horizontal\"") - 1, "\"diagonal\"");
  assert(horizontal.Load(invalid).find("orientation must be vertical or horizontal") !=
         std::string::npos);
  assert(horizontal.RenderTree() == unchanged);
}
