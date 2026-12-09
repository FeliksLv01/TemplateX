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
  templatex::TemplateAssembler initial_window;
  assert(initial_window.Load(source, 1) == "{}");
  assert(initial_window.FindElement("feed/a/title/cell/root"));
  assert(!initial_window.FindElement("feed/b/note/cell/root"));
  assert(initial_window.Load(source, 1) == "{}");
  assert(!initial_window.FindElement("feed/a/title/cell/root"));

  templatex::TemplateAssembler invalid_first_cell;
  auto bad_row = source;
  bad_row.replace(bad_row.find("\"First title\""), sizeof("\"First title\"") - 1, "123");
  assert(invalid_first_cell.Load(bad_row, 1) == "{}");
  assert(!invalid_first_cell.FindElement("feed/a/title/cell/root"));
  assert(invalid_first_cell.SetListWindow("feed", 0, 1) != "{}");
  assert(invalid_first_cell.SetListWindow("feed", 1, 1) == "{}");

  templatex::TemplateAssembler edits;
  assert(edits.Load(source, 3) == "{}");
  const auto* a = edits.FindElement("feed/a/title/cell/root");
  assert(edits.ApplyListEdit(
             R"({"field":"rows","replace":{"key":"a","type":"title","title":"Edited"}})") == "{}");
  assert(a == edits.FindElement("feed/a/title/cell/root") && a->text == "Edited");
  assert(
      edits.ApplyListEdit(
          R"({"field":"rows","before":"a","insert":{"key":"z","type":"title","title":"New"}})") ==
      "{}");
  assert(edits.FindElement("feed/z/title/cell/root") &&
         edits.FindElement("feed/a/title/cell/root") == a);
  const auto before_error = edits.RenderTree();
  for (const char* bad : {R"({"field":"rows","replace":{"key":"missing"}})",
                          R"({"field":"rows","insert":{"key":"a"}})",
                          R"({"field":"rows","before":"absent","insert":{"key":"q"}})",
                          R"({"field":"rows","replace":{"key":"a","type":"title","title":8}})"}) {
    assert(edits.ApplyListEdit(bad) != "{}" && before_error == edits.RenderTree());
  }
  assert(edits.ApplyListEdit(
             R"({"field":"rows","insert":{"key":"q","type":"title","title":"Last"}})") == "{}");
  assert(edits.SetListWindow("feed", 4, 1) == "{}");
  assert(edits.FindElement("feed/q/title/cell/root"));
  // An unchanged keyed row must still rebind if its expression read the old index.
  auto indexed_source = source;
  const std::string title_binding = "${item.title}";
  indexed_source.replace(indexed_source.find(title_binding), title_binding.size(),
                         "${index == 0 ? 'first' : item.title}");
  templatex::TemplateAssembler indexed;
  assert(indexed.Load(indexed_source, 3) == "{}");
  assert(indexed.FindElement("feed/a/title/cell/root")->text == "first");
  assert(indexed.ApplyListEdit(
             R"({"field":"rows","before":"a","insert":{"key":"z","type":"title","title":"Z"}})") ==
         "{}");
  assert(indexed.FindElement("feed/a/title/cell/root")->text == "First title");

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
  for (int i = 0; i < 1000; ++i) {
    if (i) {
      rows += ',';
    }
    rows += "{\"key\":\"" + std::to_string(i) + "\",\"type\":\"title\",\"title\":\"Row " +
            std::to_string(i) + "\",\"details\":{\"tags\":[0,1,2,3,4,5],\"summary\":\"" +
            std::string(96, 'x') + "\"}}";
  }
  auto expanded = source;
  auto begin = expanded.find("\"rows\": [");
  assert(begin != std::string::npos);
  auto start = expanded.find('[', begin);
  auto end = expanded.find(']', start);
  expanded.replace(start + 1, end - start - 1, rows);
  templatex::TemplateAssembler first_page;
  assert(first_page.Load(expanded, 3) == "{}");
  const auto* neighbor = first_page.FindElement("feed/1/title/cell/root");
  assert(neighbor);
  auto original_layout = first_page.Render(320);
  assert(original_layout.find("Row 0") != std::string::npos);
  auto before_replace = first_page.BindingEvaluations();
  assert(first_page.ApplyListEdit(
             R"({"field":"rows","replace":{"key":"0","type":"title","title":"Edit0"}})") == "{}");
  assert(first_page.BindingEvaluations() == before_replace + 2);
  assert(neighbor == first_page.FindElement("feed/1/title/cell/root") && !neighbor->NeedsLayout());
  auto changed_layout = first_page.Render(320);
  original_layout.replace(original_layout.find("Row 0"), 5, "Edit0");
  assert(original_layout.substr(original_layout.find("\"height\"")) ==
         changed_layout.substr(changed_layout.find("\"height\"")));
  before_replace = first_page.BindingEvaluations();
  assert(first_page.ApplyListEdit(
             R"({"field":"rows","replace":{"key":"999","type":"title","title":"Last"}})") == "{}");
  assert(first_page.BindingEvaluations() == before_replace && first_page.TakeMutations().empty());
  assert(
      first_page.ApplyListEdit(
          R"({"field":"rows","before":"0","insert":{"key":"head","type":"title","title":"Head"}})") ==
      "{}");
  assert(first_page.FindElement("feed/head/title/cell/root"));
  assert(first_page.FindElement("feed/1/title/cell/root") == neighbor);
  assert(first_page.SetListWindow("feed", 1000, 1) == "{}");
  assert(first_page.FindElement("feed/999/title/cell/root")->text == "Last");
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
  assert(large.FindElement("feed")->list_items.size() == 1001);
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
  templatex::TemplateAssembler music;
  assert(music.LoadBinary(load_fixture("music-home.txb"), load_fixture("music-home.data.json")) ==
         "{}");
  const auto* discover = music.FindElement("discover");
  assert(discover && discover->children.empty());
  const std::string fresh = "discover/fresh/trackSection/cell/items";
  assert(music.SetListWindow("discover", 2, 4) == "{}");
  assert(music.SetListWindow(fresh, 1, 3) == "{}");
  assert(music.SetListWindow("discover", 8, 4) == "{}");
  assert(!music.FindElement(fresh));
  assert(music.SetListWindow("discover", 2, 4) == "{}");
  assert(music.FindElement(fresh)->children.empty());
  assert(music.SetListWindow(fresh, 1, 3) == "{}");
  assert(music.FindElement(fresh)->children.size() == 3);
  assert(music.SetListWindow("discover", 0, 0) == "{}");
  assert(discover->children.empty() && !music.FindElement(fresh));

  templatex::TemplateAssembler rich;
  assert(rich.Load(load_fixture("rich-list.json")) == "{}");
  const auto rich_result = rich.SetListWindow("feed", 0, 16);
  if (rich_result != "{}") {
    std::cerr << rich_result << '\n';
  }
  assert(rich_result == "{}");
  assert(rich.FindElement("feed/0/photo/cell/title"));
  assert(rich.FindElement("feed/0/photo/cell/image"));
  auto* tap = rich.FindElement("feed/0/photo/cell/tap");
  assert(tap && !tap->action.empty());
  const auto dispatch_result = rich.Dispatch(tap->action);
  if (dispatch_result != "{}") {
    std::cerr << dispatch_result << '\n';
  }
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
  assert(horizontal_list && horizontal_list->orientation == templatex::Orientation::kHorizontal);
  assert(horizontal_list->layout.flex_direction == templatex::FlexDirection::kRow);
  const auto horizontal_window = horizontal.SetListWindow("feed", 0, 16);
  if (horizontal_window != "{}") {
    std::cerr << horizontal_window << '\n';
  }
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
    if (const auto* removed = std::get_if<templatex::RemoveChild>(&mutation)) {
      assert(removed->child.find("feed/8/photo/cell/") != 0);
    }
    if (const auto* deleted = std::get_if<templatex::DeleteNode>(&mutation)) {
      assert(deleted->id.find("feed/8/photo/cell/") != 0);
    }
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
