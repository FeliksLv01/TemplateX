#include <atomic>
#include <cassert>
#include <deque>
#include <filesystem>
#include <fstream>
#include <semaphore>
#include <thread>

#include "core/shell/prefetch_cache.h"
#include "core/shell/shell.h"
#include "platform/common/render_batch.h"

using namespace templatex;

namespace {
const std::string input =
    R"({"template":{"root":{"id":"action","type":"Button","props":{"text":"${data.rows[0].title}"},"events":{"press":{"action":"set","params":{"rows":[{"key":"a","title":"Tapped"}]}}}}},"data":{"rows":[{"key":"a","title":"Initial"}]}})";
std::binary_semaphore measuring(0);
std::binary_semaphore resume(0);

void PausedMeasure(void*, const TXTextMeasureSpec*, float, int, float, int, float* w, float* h) {
  static std::atomic_bool first{true};
  if (first.exchange(false)) {
    measuring.release();
    resume.acquire();
  }
  *w = 80;
  *h = 20;
}

class Queue final : public TaskRunner {
 public:
  bool RunsTasksOnCurrentThread() const override { return true; }

  bool Post(Task task) override {
    tasks_.push_back(std::move(task));
    return true;
  }

  void Drain() {
    while (!tasks_.empty()) {
      auto next = std::move(tasks_.front());
      tasks_.pop_front();
      next();
    }
  }

 private:
  std::deque<Task> tasks_;
};
}  // namespace

int main() {
  PrefetchCache cache;
  auto prepare = [&](const std::string& key) {
    return cache.Prepare(key, cache.Reserve(key), input, 320, 16, {}, nullptr);
  };
  auto take = [&](const std::string& key) { return cache.Consume(key, input, 320, {}, nullptr); };
  auto ticket = cache.Reserve("pending");
  cache.Cancel("pending");
  assert(!cache.Prepare("pending", ticket, input, 320, 16, {}, nullptr));
  assert(prepare("cancel"));
  cache.Cancel("cancel");
  assert(!take("cancel"));
  const std::string text =
      R"({"template":{"root":{"id":"t","type":"Text","props":{"text":"pending"}}},"data":{}})";
  auto old = cache.Reserve("same");
  std::thread stale([&] { assert(!cache.Prepare("same", old, text, 320, 0, {}, PausedMeasure)); });
  measuring.acquire();
  cache.Clear();
  assert(prepare("same"));
  resume.release();
  stale.join();
  assert(take("same"));
  for (int i = 0; i <= 20; ++i) {
    assert(prepare(std::to_string(i)));
  }
  assert(!take("0"));
  for (int i = 1; i <= 20; ++i) {
    assert(take(std::to_string(i)));
  }

  for (int i = 0; i < 40; ++i) {
    std::atomic<int> consumed{};
    std::thread worker([&] { assert(prepare("race")); });
    std::thread consumer([&] {
      if (take("race")) {
        ++consumed;
      }
    });
    worker.join();
    consumer.join();
    if (take("race")) {
      ++consumed;
    }
    assert(consumed == 1);
  }

  auto ui = std::make_shared<Queue>();
  auto runners = TaskRunners::Create(ThreadStrategy::kAllOnUI, ui);
  std::string output;
  std::string handle;
  auto capture = [&](RenderCommit commit) {
    for (auto& mutation : commit.batch.mutations) {
      if (auto event = std::get_if<SetEvent>(&mutation)) {
        handle = event->handle;
        // Handles are instance-local. Compare the binding target and the visual batch.
        event->handle.clear();
      }
    }
    output = EncodeRenderBatch(commit.batch);
  };
  auto check = [](uint64_t, const std::string& error) { assert(error.empty()); };
  {
    Shell shell(runners, nullptr, nullptr, {}, capture, check);
    assert(prepare("card"));
    assert(shell.Consume(cache, "card", input, 320));
    assert(output.find("Initial") != output.npos && !handle.empty());
    shell.UpdateData(R"({"rows":[{"key":"a","title":"Updated"}]})");
    ui->Drain();
    assert(output.find("Updated") != output.npos);
    shell.ApplyListEdit(R"({"field":"rows","replace":{"key":"a","title":"Edited"}})");
    ui->Drain();
    assert(output.find("Edited") != output.npos);
    shell.Dispatch(handle);
    ui->Drain();
    assert(output.find("Tapped") != output.npos);
  }
  ui->Drain();
  {
    std::ifstream stream(std::filesystem::path(__FILE__).parent_path().parent_path() /
                         "examples/shared/typed-list.json");
    const std::string list(std::istreambuf_iterator<char>{stream}, {});
    assert(cache.Prepare("list", cache.Reserve("list"), list, 320, 1, {}, nullptr));
    Shell shell(runners, nullptr, nullptr, {}, capture, check);
    assert(!shell.Consume(cache, "list", input, 320));
    assert(shell.Consume(cache, "list", list, 320));
    assert(output.find("First title") != output.npos);
    shell.SetListWindow("feed", 1, 1);
    ui->Drain();
    assert(output.find("A reusable note") != output.npos);
    shell.Resize(280);
    ui->Drain();
    assert(output.find("280") != output.npos);
  }
  ui->Drain();
  auto mount = [&](bool try_cache) {
    Shell shell(runners, nullptr, nullptr, {}, capture, check);
    if (try_cache) {
      assert(!shell.Consume(cache, "card", input, 280));
    }
    output.clear();
    shell.Load(input, 280, 16);
    ui->Drain();
    assert(output.find("280") != output.npos);
    return output;
  };
  assert(prepare("card"));
  auto fallback = mount(true);
  assert(fallback == mount(false));
  ui->Drain();
}
