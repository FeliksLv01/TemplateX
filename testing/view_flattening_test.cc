#include <algorithm>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "core/renderer/dom/element_manager.h"
#include "core/renderer/template_assembler.h"
#include "core/renderer/ui_wrapper/layout/layout_context.h"

using namespace templatex;

namespace {

template <class T>
std::vector<T> Ops(const MutationBatch& batch) {
  std::vector<T> ops;
  for (const auto& op : batch) {
    if (auto item = std::get_if<T>(&op)) {
      ops.push_back(*item);
    }
  }
  return ops;
}

std::shared_ptr<Element> Node(std::string id, ComponentType type) {
  auto node = std::make_shared<Element>();
  node->id = std::move(id);
  node->type = type;
  return node;
}

void CheckCard() {
  ElementManager manager;
  auto root = Node("root", ComponentType::kColumn);
  root->layout.padding = 10;
  // 17 rows, 18 labels. The first row exercises sibling order.
  for (int i = 0; i < 17; ++i) {
    auto row = Node("r" + std::to_string(i), ComponentType::kRow);
    row->layout.flex_direction = FlexDirection::kRow;
    row->layout.padding = 3;
    for (int j = 0; j < (i == 0 ? 2 : 1); ++j) {
      auto text = Node(row->id + "-" + std::to_string(j), ComponentType::kText);
      text->layout.height = 20;
      text->layout.width = 40;
      text->text = "Label";
      row->children.push_back(text);
    }
    root->children.push_back(row);
  }
  assert(manager.Apply(root).ok());
  auto initial = manager.TakeMutations();
  auto full_count = initial.size() + 36 + 1;  // Original pass-through, frames and root size.
  LayoutContext context(true);
  auto render = [&](MutationBatch batch) {
    assert(context.Apply(batch).ok());
    auto snapshot = context.Render(300, nullptr, nullptr, 1);
    assert(snapshot.find("\"id\":\"r0\"") != std::string::npos);
    return context.TakeRenderBatch().mutations;
  };
  auto mount = render(initial);
  assert(Ops<CreateNode>(mount).size() == 19);
  auto frames = Ops<SetLayout>(mount);
  assert(frames.size() == 19 && frames[1].id == "r0-0" && frames[1].x == 13 && frames[1].y == 13);
  assert(frames[2].id == "r0-1" && frames[2].x == 53);
  for (const auto& prop : Ops<SetProperty>(mount)) {
    assert(prop.name == "text" || (prop.name == "padding" && prop.id == "root"));
  }
  assert(mount.size() < full_count / 4);
  std::cout << "Mount: 36 -> 19 nodes; " << full_count << " -> " << mount.size() << " operations\n";

  auto transition = [&](MutationBatch edit, bool retained) {
    auto ops = render(std::move(edit));
    auto creates = Ops<CreateNode>(ops);
    auto deletes = Ops<DeleteNode>(ops);
    if (retained) {
      assert(creates.size() == 1 && creates.front().id == "r0" && deletes.empty());
    } else {
      assert(deletes.size() == 1 && deletes.front().id == "r0" && creates.empty());
    }
    auto inserts = Ops<InsertChild>(ops);
    assert(inserts.size() == (retained ? 3 : 2));
    auto removes = Ops<RemoveChild>(ops);
    assert(removes.size() == (retained ? 2 : 3));
    auto move = inserts.end() - 2;
    assert(move->parent == (retained ? "r0" : "root") && move->child == "r0-0" && move->index == 0);
    assert((move + 1)->child == "r0-1" && (move + 1)->index == 1);
    auto layouts = Ops<SetLayout>(ops);
    auto frame =
        std::find_if(layouts.begin(), layouts.end(), [](auto& f) { return f.id == "r0-0"; });
    assert(frame != layouts.end() && frame->x == (retained ? 3 : 13) && frame->y == frame->x);
  };
  const auto style = PropertyDomain::kStyle;
  for (auto [name, value] : Value::Object{{"backgroundColor", Value(std::string("#FFFFFF"))},
                                          {"borderRadius", Value(4.)},
                                          {"opacity", Value(.5)}}) {
    transition({SetProperty{"r0", style, name, value}}, true);
    transition({SetProperty{"r0", style, name, std::nullopt}}, false);
  }
  transition({SetEvent{"r0", "tap"}}, true);
  transition({SetEvent{"r0", ""}}, false);
  for (double size : {22., 15.}) {
    auto changed = Ops<SetProperty>(render({SetProperty{"r0-0", style, "fontSize", Value(size)}}));
    assert(changed.size() == 1 && changed.front().value == Value(size));
  }
  // A rotation requires just one move, even with all row wrappers flattened.
  auto reordered = render({RemoveChild{"root", "r1"}, InsertChild{"root", "r1", 16}});
  auto moved = Ops<InsertChild>(reordered);
  assert(Ops<RemoveChild>(reordered).size() == 1 && moved.size() == 1);
  assert(moved[0].child == "r1-0" && moved[0].index == 17);
}

void CheckSharedCard() {
  auto path =
      std::filesystem::path(__FILE__).parent_path().parent_path() / "examples/shared/card.json";
  std::ifstream file(path);
  TemplateAssembler assembler;
  assert(assembler.Load(std::string(std::istreambuf_iterator<char>{file}, {})) == "{}");
  auto original = assembler.TakeMutations();
  LayoutContext context(true);
  assert(context.Apply(original).ok());
  auto measure = [](void*, const char*, float width, int, float, int, float* w, float* h) {
    *w = std::isfinite(width) ? std::min(width, 80.f) : 80.f;
    *h = 20;
  };
  assert(context.Render(390, measure, nullptr, 1, false) == "{}");
  auto batch = context.TakeRenderBatch().mutations;
  auto nodes = Ops<CreateNode>(original).size();
  auto retained = Ops<CreateNode>(batch).size();
  auto original_count = original.size() + nodes + 1;
  std::cout << "Shared card: " << nodes << " -> " << retained << " nodes; " << original_count
            << " -> " << batch.size() << " operations\n";
  assert(retained < nodes && batch.size() < original_count / 2);
}

void CheckClippingAndRows() {
  LayoutContext context(true);
  auto style = PropertyDomain::kStyle;
  MutationBatch initial{CreateNode{"list", ComponentType::kList, {}},
                        SetRoot{"list"},
                        SetProperty{"list", PropertyDomain::kProps, "virtualList", Value(true)},
                        SetProperty{"list", style, "gap", Value(5.)},
                        CreateNode{"row", ComponentType::kRow, {}},
                        InsertChild{"list", "row", 0},
                        CreateNode{"clip", ComponentType::kView, {}},
                        InsertChild{"row", "clip", 0},
                        SetProperty{"clip", style, "width", Value(50.)},
                        SetProperty{"clip", style, "height", Value(50.)},
                        CreateNode{"inner", ComponentType::kView, {}},
                        InsertChild{"clip", "inner", 0},
                        SetProperty{"inner", style, "overflow", Value(std::string("visible"))},
                        CreateNode{"image", ComponentType::kImage, {}},
                        InsertChild{"inner", "image", 0},
                        SetProperty{"image", style, "width", Value(70.)},
                        SetProperty{"image", style, "height", Value(20.)}};
  assert(context.Apply(initial).ok() && context.Render(300, nullptr, nullptr, 1, false) == "{}");
  auto batch = context.TakeRenderBatch().mutations;
  auto creates = Ops<CreateNode>(batch);
  for (auto id : {"clip", "row"}) {
    assert(std::any_of(creates.begin(), creates.end(), [&](auto& n) { return n.id == id; }));
  }
  auto properties = Ops<SetProperty>(batch);
  assert(std::any_of(properties.begin(), properties.end(),
                     [](auto& p) { return p.id == "list" && p.name == "gap"; }));
  assert(context.Apply({SetProperty{"image", style, "width", Value(50.)}}).ok());
  assert(context.Render(300, nullptr, nullptr, 1, false) == "{}");
  auto removed = Ops<DeleteNode>(context.TakeRenderBatch().mutations);
  assert(std::any_of(removed.begin(), removed.end(), [](auto& op) { return op.id == "clip"; }));
  assert(std::none_of(removed.begin(), removed.end(), [](auto& op) { return op.id == "row"; }));
}
}  // namespace

int main() {
  CheckSharedCard();
  CheckCard();
  CheckClippingAndRows();
}
