#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "core/renderer/template_assembler.h"

int main() {
  const auto fixture = std::filesystem::path(__FILE__).parent_path().parent_path() /
                       "examples/shared/typed-list.json";
  std::ifstream input(fixture);
  assert(input.good());
  const std::string source(std::istreambuf_iterator<char>{input}, {});
  templatex::TemplateAssembler instance;
  assert(instance.Load(source) == "{}");
  assert(instance.FindElement("feed") && !instance.FindElement("feed/a/title/cell/root"));
  assert(instance.RenderTree().find("listItems") != std::string::npos);
  assert(instance.SetListWindow("feed", 0, 3) == "{}");
  auto* first = instance.FindElement("feed/a/title/cell/root");
  auto* note = instance.FindElement("feed/b/note/cell/root");
  assert(first && note && instance.FindElement("feed/c/title/cell/root"));
  assert(instance.RenderTree().find("First title") != std::string::npos);
  instance.TakeMutations();

  assert(
      instance.UpdateData(
          R"({"rows":[{"key":"c","type":"title","title":"Second title"},{"key":"a","type":"title","title":"Updated title"},{"key":"b","type":"note","note":"A reusable note"}]})") ==
      "{}");
  assert(instance.FindElement("feed/a/title/cell/root") == first);
  assert(instance.FindElement("feed/b/note/cell/root") == note);
  assert(instance.RenderTree().find("Updated title") != std::string::npos);
  assert(!instance.TakeMutations().empty());

  const auto stable = instance.RenderTree();
  assert(
      instance
          .UpdateData(
              R"({"rows":[{"key":"a","type":"title","title":"One"},{"key":"a","type":"note","note":"Two"}]})")
          .find("duplicate list item key") != std::string::npos);
  assert(instance.RenderTree() == stable);
  assert(instance.UpdateData(R"({"rows":[{"key":"a","type":"missing","title":"One"}]})")
             .find("unknown list cell type") != std::string::npos);
  assert(instance.RenderTree() == stable);
  assert(instance.UpdateData(R"({"rows":[{"key":"a","type":"title","title":7}]})")
             .find("must be string") != std::string::npos);
  assert(instance.RenderTree() == stable);

  assert(instance.UpdateData(R"({"rows":[{"key":"a","type":"note","note":"Changed shape"}]})") ==
         "{}");
  assert(!instance.FindElement("feed/a/title/cell/root"));
  assert(instance.FindElement("feed/a/note/cell/root"));
  assert(instance.RenderTree().find("Changed shape") != std::string::npos);

  templatex::TemplateAssembler large;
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
  auto* cached = large.FindElement("feed/240/title/cell/root");
  assert(cached);
  assert(large.FindElement("feed/300/title/cell/root"));
  assert(large.NodeStatistics().created - large.NodeStatistics().removed <= 34);
  const auto evaluations = large.BindingEvaluations();
  assert(large.SetListWindow("feed", 240, 16) == "{}");
  assert(large.FindElement("feed/240/title/cell/root") == cached);
  assert(large.BindingEvaluations() == evaluations);
  const auto cached_tree = large.RenderTree();
  assert(large.SetListWindow("feed", 240, 33).find("32 cells") != std::string::npos);
  assert(large.RenderTree() == cached_tree);
  assert(large.SetListWindow("feed", 300, 16) == "{}");
  const auto* anchored = large.FindElement("feed/300/title/cell/root");
  assert(
      large.UpdateData("{\"rows\":[{\"key\":\"new\",\"type\":\"title\",\"title\":\"Inserted\"}," +
                       rows + "]}") == "{}");
  assert(large.FindElement("feed/300/title/cell/root") == anchored);
  assert(large.FindElement("feed")->list_items.size() == 501);
  assert(!large.FindElement("feed/new/title/cell/root"));

  templatex::TemplateAssembler variable_height;
  assert(
      variable_height.Load(
          R"({"template":{"components":{"Dynamic":{"props":{"height":"number"},"root":{"id":"root","type":"View","style":{"height":"${props.height}"}}}},"root":{"id":"feed","type":"List","props":{"items":"${data.rows}"},"style":{"height":120},"cells":{"dynamic":{"component":"Dynamic","props":{"height":"${item.height}"}}}}},"data":{"rows":[{"key":"a","type":"dynamic","height":120}]}})") ==
      "{}");
  assert(variable_height.SetListWindow("feed", 0, 1) == "{}");
  const auto* dynamic_list = variable_height.FindElement("feed");
  const auto* dynamic_cell = variable_height.FindElement("feed/a/dynamic/cell/root");
  assert(dynamic_list && dynamic_cell && dynamic_cell->layout.height == 120);
  const auto* metadata =
      std::get_if<templatex::Value::Object>(&dynamic_list->list_items[0].storage());
  assert(metadata);
  assert(std::get<double>(metadata->at("estimatedHeight").storage()) == 44);

  auto load_fixture = [](const char* name) {
    const auto path =
        std::filesystem::path(__FILE__).parent_path().parent_path() / "examples/shared" / name;
    std::ifstream file(path);
    assert(file.good());
    return std::string(std::istreambuf_iterator<char>{file}, {});
  };
  templatex::TemplateAssembler rich;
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
  assert(rich.FindElement("feed/0/photo/cell/root"));
  assert(rich.SetListWindow("feed", 0, 0) == "{}");
  assert(!rich.FindElement("feed/0/photo/cell/root"));
  assert(rich.SetListWindow("feed", 16, 8) == "{}");
  assert(rich.FindElement("feed/22/photo/cell/image"));

  templatex::TemplateAssembler stress;
  assert(stress.Load(load_fixture("list-stress.json")) == "{}");
  assert(stress.SetListWindow("feed", 8, 16) == "{}");
  auto* stress_cell = stress.FindElement("feed/8/photo/cell/root");
  assert(stress_cell);
  const auto height = stress_cell->layout.height.value();
  for (const char* button : {"prepend", "reorder", "grow"}) {
    assert(stress.Dispatch(stress.FindElement(button)->action) == "{}");
    const auto* feed = stress.FindElement("feed");
    assert(feed->list_items.size() == (std::string(button) == "prepend" ? 121 : 120));
    assert(stress.SetListWindow("feed",
                                std::string(button) == "prepend"   ? 9
                                : std::string(button) == "reorder" ? 111
                                                                   : 8,
                                16) == "{}");
    assert(stress.FindElement("feed/8/photo/cell/root"));
    assert(stress.FindElement("feed")->children.size() <= 32);
  }
  assert(stress.FindElement("feed/8/photo/cell/root")->layout.height == height + 60);

  templatex::TemplateAssembler horizontal;
  const auto horizontal_source = load_fixture("horizontal-list.json");
  assert(horizontal.Load(horizontal_source) == "{}");
  auto* horizontal_list = horizontal.FindElement("feed");
  assert(horizontal_list && horizontal_list->list_orientation == "horizontal");
  assert(horizontal_list->layout.flex_direction == templatex::FlexDirection::kRow);
  const auto horizontal_window = horizontal.SetListWindow("feed", 0, 16);
  if (horizontal_window != "{}") std::cerr << horizontal_window << '\n';
  assert(horizontal_window == "{}");
  horizontal.TakeMutations();
  const auto* selected_image = horizontal.FindElement("feed/0/photo/cell/image");
  assert(horizontal.Dispatch(horizontal.FindElement("feed/0/photo/cell/tap")->action) == "{}");
  assert(horizontal.FindElement("feed/0/photo/cell/tap")->text == "已选中");
  assert(horizontal.FindElement("feed/1/photo/cell/tap")->text == "选中");
  assert(horizontal.FindElement("feed/0/photo/cell/root")->background_color == "#fff3d6");
  assert(horizontal.FindElement("feed/0/photo/cell/image") == selected_image);
  horizontal.TakeMutations();
  assert(horizontal.Dispatch(horizontal.FindElement("feed/0/photo/cell/tap")->action) == "{}");
  assert(horizontal.TakeMutations().empty());
  assert(horizontal.Dispatch(horizontal.FindElement("feed/1/photo/cell/tap")->action) == "{}");
  assert(horizontal.FindElement("feed/0/photo/cell/tap")->text == "选中");
  assert(horizontal.FindElement("feed/1/photo/cell/tap")->text == "已选中");
  assert(horizontal.FindElement("feed/0/photo/cell/root")->background_color == "#fffdf9");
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
  assert(horizontal.SetListWindow("feed", 0, 0) == "{}");
  assert(!horizontal.FindElement("feed/1/photo/cell/tap"));
  assert(horizontal.SetListWindow("feed", 0, 16) == "{}");
  assert(horizontal.FindElement("feed/1/photo/cell/tap")->text == "已选中");
  assert(horizontal.FindElement("feed/0/photo/cell/tap")->text == "选中");
  const auto unchanged = horizontal.RenderTree();
  auto invalid = horizontal_source;
  auto position = invalid.find("\"horizontal\"");
  assert(position != std::string::npos);
  invalid.replace(position, sizeof("\"horizontal\"") - 1, "\"diagonal\"");
  assert(horizontal.Load(invalid).find("orientation must be vertical or horizontal") !=
         std::string::npos);
  assert(horizontal.RenderTree() == unchanged);
}
