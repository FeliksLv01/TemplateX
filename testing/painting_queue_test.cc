#include <cassert>
#include <deque>
#include <map>
#include <set>
#include <stdexcept>
#include <type_traits>

#include "core/base/threading/actor.h"
#include "core/renderer/renderer.h"
#include "core/renderer/template_assembler.h"
#include "core/shell/shell.h"
#include "platform/common/render_batch.h"

using namespace templatex;

namespace {

class ManualRunner final : public TaskRunner {
 public:
  bool Post(Task task) override {
    tasks.push_back(std::move(task));
    return true;
  }

  bool RunsTasksOnCurrentThread() const override { return true; }

  void Drain() {
    while (!tasks.empty()) {
      auto task = std::move(tasks.front());
      tasks.pop_front();
      task();
    }
  }

  std::deque<Task> tasks;
};

class RecordingRenderer final : public Renderer {
 public:
  Status Apply(const RenderBatch& batch) override {
    for (const auto& mutation : batch.mutations) {
      std::visit(
          [&](const auto& op) {
            using T = std::decay_t<decltype(op)>;
            if constexpr (std::is_same_v<T, CreateNode>) {
              assert(nodes.insert(op.id).second);
              ++creates;
            } else if constexpr (std::is_same_v<T, DeleteNode>) {
              assert(nodes.erase(op.id) == 1);
              frames.erase(op.id);
              ++deletes;
            } else if constexpr (std::is_same_v<T, SetLayout>) {
              assert(nodes.contains(op.id));
              frames[op.id] = {op.x, op.y, op.width, op.height};
              ++layouts;
            } else if constexpr (std::is_same_v<T, SetProperty> || std::is_same_v<T, SetEvent>) {
              assert(nodes.contains(op.id));
            } else if constexpr (std::is_same_v<T, InsertChild> || std::is_same_v<T, RemoveChild>) {
              assert(nodes.contains(op.parent) && nodes.contains(op.child));
            } else if constexpr (std::is_same_v<T, SetRootSize>) {
              size = {op.width, op.height};
            }
          },
          mutation);
      operations.push_back(mutation);
    }
    return Status::Ok();
  }

  std::set<std::string> nodes;
  std::map<std::string, Rect> frames;
  Size size;
  size_t creates = 0;
  size_t deletes = 0;
  size_t layouts = 0;
  MutationBatch operations;
};

const char* instance =
    R"({"template":{"root":{"id":"root","type":"Column","style":{"padding":10},"children":[{"id":"container","type":"Column","style":{"padding":5,"backgroundColor":"#FFFFFF"},"children":[{"id":"image","type":"Image","style":{"width":40,"height":20},"props":{"url":"${data.url}"}}]}]}},"data":{"url":"one"}})";

}  // namespace

int main() {
  // Actor failures are terminal and release their implementation on its runner.
  for (bool factory_failure : {false, true}) {
    auto runner = std::make_shared<ManualRunner>();
    int failures = 0;
    int destroyed = 0;
    int operations = 0;

    struct Owned {
      int& destroyed;

      ~Owned() { ++destroyed; }
    };

    Actor<Owned> actor(
        runner,
        [&]() -> std::unique_ptr<Owned> {
          if (factory_failure) {
            throw std::runtime_error("factory");
          }
          return std::unique_ptr<Owned>(new Owned{destroyed});
        },
        [&] { ++failures; });
    actor.Act([&](Owned&) {
      ++operations;
      throw std::runtime_error("operation");
    });
    actor.Act([&](Owned&) { ++operations; });
    runner->Drain();
    assert(failures == 1 && operations == (factory_failure ? 0 : 1));
    assert(destroyed == (factory_failure ? 0 : 1));
    assert(!actor.Act([](Owned&) {}));
    actor.Close();
    runner->Drain();
  }
  const auto encoded =
      EncodeRenderBatch({{SetProperty{"a", PropertyDomain::kProps, "nullable", Value()},
                          SetProperty{"a", PropertyDomain::kProps, "removed", std::nullopt},
                          SetLayout{"a", 1, 2, 3, 4}}});
  assert(encoded.find("\"remove\":false,\"value\":null") != std::string::npos);
  assert(encoded.find("\"remove\":true}") != std::string::npos);
  assert(encoded.find("\"op\":\"layout\"") != std::string::npos &&
         encoded.find("nodes") == std::string::npos);
  TemplateAssembler source;
  assert(source.Load(instance) == "{}");
  TemplateAssembler::RenderCache layout(true);
  RecordingRenderer renderer;
  auto render = [&] {
    auto snapshot = source.PrepareRender(300)(nullptr, nullptr, layout);
    assert(snapshot.find("error") == std::string::npos);
    auto batch = layout.TakeRenderBatch();
    assert(renderer.Apply(batch).ok());
    return batch;
  };
  auto mount = render();
  assert(renderer.creates == 3 && renderer.layouts == 3);
  assert(renderer.frames.at("image").x == 5 && renderer.frames.at("image").y == 5);
  assert(renderer.frames.at("container").x == 10 && renderer.frames.at("container").y == 10);
  assert(renderer.size.width == 300 && renderer.size.height == 50);
  assert(layout.TakeRenderBatch().mutations.empty());
  assert(render().mutations.empty());
  const auto requests = layout.layout_requests;
  const auto prepared = layout.prepared_layout_nodes;
  assert(source.UpdateData(R"({"url":"two"})") == "{}");
  auto paint = render();
  assert(paint.mutations.size() == 1 &&
         std::holds_alternative<SetProperty>(paint.mutations.front()));
  assert(layout.layout_requests == requests && layout.prepared_layout_nodes == prepared);
  // Moving the ancestor in absolute space does not resend an unchanged child's
  // parent-relative frame. No retained node is recreated.
  std::string moved(instance);
  moved.replace(moved.find("\"padding\":10"), std::string("\"padding\":10").size(),
                "\"padding\":20");
  assert(source.Load(moved) == "{}");
  auto moved_batch = render();
  assert(renderer.creates == 3 && renderer.frames.at("container").x == 20);
  for (const auto& op : moved_batch.mutations) {
    if (const auto* frame = std::get_if<SetLayout>(&op)) {
      assert(frame->id != "image");
    }
  }
  // A recreated node needs a frame even if its ID, type and geometry are equal.
  assert(source.Load(
             R"({"template":{"root":{"id":"root","type":"Column","children":[]}},"data":{}})") ==
         "{}");
  assert(source.Load(moved) == "{}");
  auto recreated = render();
  bool image_frame = false;
  for (const auto& op : recreated.mutations) {
    if (const auto* frame = std::get_if<SetLayout>(&op); frame && frame->id == "image") {
      image_frame = true;
    }
  }
  assert(image_frame && renderer.creates == 5 && renderer.deletes == 2);

  // A failed measurement must not lose the mount or its later property update.
  TemplateAssembler retry_source;
  assert(
      retry_source.Load(
          R"({"template":{"root":{"id":"text","type":"Text","props":{"text":"${data.text}"}}},"data":{"text":"first"}})") ==
      "{}");
  TemplateAssembler::RenderCache retry(true);
  assert(retry_source.PrepareRender(300)(nullptr, nullptr, retry).find("error") !=
         std::string::npos);
  assert(retry.TakeRenderBatch().mutations.empty());
  assert(retry_source.UpdateData(R"({"text":"second"})") == "{}");
  auto measure = [](void*, const char*, float, int, float, int, float* width, float* height) {
    *width = 100;
    *height = 20;
  };
  assert(retry_source.PrepareRender(300)(measure, nullptr, retry).find("error") ==
         std::string::npos);
  auto recovered = retry.TakeRenderBatch();
  RecordingRenderer recovered_renderer;
  assert(recovered_renderer.Apply(recovered).ok() && recovered_renderer.creates == 1 &&
         recovered_renderer.layouts == 1);
  std::vector<std::string> texts;
  for (const auto& op : recovered.mutations) {
    if (auto* property = std::get_if<SetProperty>(&op); property && property->name == "text") {
      texts.push_back(std::get<std::string>(property->value->storage()));
    }
  }
  assert((texts == std::vector<std::string>{"second"}));

  auto ui = std::make_shared<ManualRunner>();
  std::deque<Task> frames;
  RecordingRenderer queued;
  int commits = 0;
  UIOperationQueue queue(
      ui,
      [&](RenderCommit commit) {
        ++commits;
        assert(queued.Apply(commit.batch).ok());
      },
      [&](Task task) { frames.push_back(std::move(task)); });
  auto flush = [&] {
    assert(frames.size() == 1);
    auto task = std::move(frames.front());
    frames.pop_front();
    task();
  };
  queue.Submit(
      {1, "", "", {{CreateNode{"a", ComponentType::kView, {}}, SetLayout{"a", 0, 0, 10, 10}}}});
  queue.Submit({2,
                "",
                "",
                {{DeleteNode{"a"}, CreateNode{"a", ComponentType::kView, {}},
                  SetLayout{"a", 0, 0, 20, 20}}}});
  queue.Submit({2, "", "", {{DeleteNode{"a"}}}});  // Duplicate ignored, not appended.
  queue.Submit({1, "", "", {{DeleteNode{"a"}}}});
  assert(frames.empty() && commits == 0);  // Initial mount is async but does not wait for vsync.
  ui->Drain();
  assert(frames.empty());
  assert(commits == 1 && queued.creates == 2 && queued.deletes == 1 && queued.layouts == 2);
  assert(queued.operations.size() == 5 && queued.frames.at("a").width == 20);
  queue.Submit({3, "", "", {{SetLayout{"a", 0, 0, 30, 30}}}});
  flush();
  assert(commits == 2 && queued.frames.at("a").width == 30);
  queue.Submit({4, "", "", {{DeleteNode{"a"}}}});
  queue.Close();
  flush();
  assert(commits == 2 && queued.nodes.contains("a"));
  // Drain the current batch before calling the host: submissions from inside
  // that callback belong to the next frame, not the batch being iterated.
  std::vector<uint64_t> reentrant_ids;
  UIOperationQueue* reentrant_pointer = nullptr;
  UIOperationQueue reentrant(
      ui,
      [&](RenderCommit commit) {
        reentrant_ids.push_back(commit.request_id);
        if (commit.request_id == 1) {
          reentrant_pointer->Submit({2, "", "", {}});
        }
      },
      [&](Task task) { frames.push_back(std::move(task)); });
  reentrant_pointer = &reentrant;
  reentrant.Submit({1, "", "", {}});
  assert(frames.empty());
  ui->Drain();
  assert((reentrant_ids == std::vector<uint64_t>{1}));
  flush();
  assert((reentrant_ids == std::vector<uint64_t>{1, 2}));

  // Closing before the initial UI task cancels the mount, just as it cancels
  // a later frame. There must be no callback or retained native creation.
  int cancelled_mounts = 0;
  UIOperationQueue cancelled(
      ui, [&](RenderCommit) { ++cancelled_mounts; },
      [&](Task task) { frames.push_back(std::move(task)); });
  cancelled.Submit({1, "", "", {}});
  cancelled.Close();
  ui->Drain();
  assert(cancelled_mounts == 0 && frames.empty());

  auto capture = std::make_shared<int>(42);
  std::weak_ptr<int> weak_capture = capture;
  std::unique_ptr<UIOperationQueue> self_closing;
  self_closing =
      std::make_unique<UIOperationQueue>(ui, [owned = capture, &self_closing](RenderCommit) {
        self_closing.reset();
        assert(*owned == 42);  // Closure storage must survive destruction of its owner.
      });
  capture.reset();
  self_closing->Submit({1, "", "", {}});
  ui->Drain();
  assert(weak_capture.expired());

  // Real Shell caller delivers the typed stream, not only compatibility JSON.
  auto platform_renderer = std::make_shared<RecordingRenderer>();
  auto& shell_renderer = *platform_renderer;
  size_t results = 0;
  size_t deliveries = 0;
  Shell shell(
      TaskRunners::Create(ThreadStrategy::kAllOnUI, ui), nullptr, nullptr, [] {},
      [&](RenderCommit commit) {
        ++deliveries;
        assert(commit.snapshot.empty());
      },
      [&](uint64_t, const std::string& error) {
        assert(error.empty());
        ++results;
      },
      [&](Task task) { frames.push_back(std::move(task)); }, false, platform_renderer);
  shell.Load(instance, 300);
  shell.UpdateData(R"({"url":"two"})");
  shell.UpdateData(R"({"url":"three"})");
  ui->Drain();
  assert(results == 3 && deliveries == 1 && frames.empty());
  assert(deliveries == 1 && shell_renderer.creates == 3 && shell_renderer.layouts == 3);
  std::vector<std::string> urls;
  for (const auto& op : shell_renderer.operations) {
    if (auto* property = std::get_if<SetProperty>(&op); property && property->name == "url") {
      urls.push_back(std::get<std::string>(property->value->storage()));
    }
  }
  assert((urls == std::vector<std::string>{"one", "two", "three"}));
  shell.UpdateData(R"({"url":"cancelled"})");
  ui->Drain();
  assert(frames.size() == 1);
  auto applied_operations = shell_renderer.operations.size();
  shell.Close();
  flush();  // The host can deliver a frame before the UI teardown task runs.
  assert(shell_renderer.operations.size() == applied_operations && deliveries == 1);
  ui->Drain();

  class FailingRenderer final : public Renderer {
   public:
    int calls = 0;
    bool throws = false;

    Status Apply(const RenderBatch&) override {
      ++calls;
      if (throws) {
        throw std::runtime_error("platform throw");
      }
      return Status::Internal("platform rejected batch");
    }
  };

  for (bool throws : {false, true}) {
    auto failing = std::make_shared<FailingRenderer>();
    failing->throws = throws;
    int reports = 0;
    int delivered = 0;
    UIOperationQueue rejected(
        ui, [&](RenderCommit) { ++delivered; }, {}, failing,
        [&](uint64_t, const std::string& error) {
          ++reports;
          assert(!error.empty());
        });
    rejected.Submit({1, "", "", {}});
    ui->Drain();
    rejected.Submit({2, "", "", {}});
    ui->Drain();
    assert(failing->calls == 1 && reports == 1 && delivered == 0);
  }
}
