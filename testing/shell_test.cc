#include "core/shell/shell.h"

#include <array>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <future>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "core/renderer/template_assembler.h"

using namespace templatex;

namespace {
class ManualRunner final : public TaskRunner {
 public:
  bool Post(Task task) override {
    {
      std::lock_guard lock(mutex_);
      tasks_.push_back(std::move(task));
    }
    cv_.notify_one();
    return true;
  }

  bool RunsTasksOnCurrentThread() const override { return owner_ == std::this_thread::get_id(); }

  void Until(std::function<bool()> done) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!done()) {
      Task task;
      {
        std::unique_lock lock(mutex_);
        if (!cv_.wait_until(lock, deadline, [&] { return !tasks_.empty(); })) {
          assert(done());
          return;
        }
        task = std::move(tasks_.front());
        tasks_.pop_front();
      }
      task();
    }
  }

 private:
  std::thread::id owner_ = std::this_thread::get_id();
  std::mutex mutex_;
  std::condition_variable cv_;
  std::deque<Task> tasks_;
};

const char* instance =
    R"({"template":{"root":{"id":"label","type":"Text","props":{"text":"${data.title}"}}},"data":{"title":"initial"}})";

void Measure(void* context, const char*, float, int, float, int, float* w, float* h) {
  if (context) {
    assert(static_cast<TaskRunner*>(context)->RunsTasksOnCurrentThread());
  }
  *w = 80;
  *h = 20;
}

void CountMeasure(void* context, const char*, float, int, float, int, float* w, float* h) {
  ++*static_cast<int*>(context);
  *w = 80;
  *h = 20;
}
// Close one instance during native measurement and others before actor initialization.
void TestSharedWorkerClose() {
  auto ui = std::make_shared<ManualRunner>();
  auto worker = CreateWorkerTaskRunner();
  TaskRunners runners{ui, worker, worker};
  struct Measurement {
    std::promise<void> entered;
    std::promise<void> resume;
  } measurement;
  auto measure = [](void* context, const char*, float, int, float, int, float* w, float* h) {
    auto& gate = *static_cast<Measurement*>(context);
    gate.entered.set_value();
    if (gate.resume.get_future().wait_for(std::chrono::seconds(5)) != std::future_status::ready) {
      std::abort();
    }
    *w = 80;
    *h = 20;
  };
  constexpr size_t count = 50;
  std::array<int, count> releases{};
  std::vector<std::unique_ptr<Shell>> shells;
  size_t survivor_sequence = 0;
  for (size_t i = 0; i < count; ++i) {
    shells.push_back(std::make_unique<Shell>(
        runners, i == 0 ? +measure : Measure,
        i == 0 ? static_cast<void*>(&measurement) : worker.get(),
        [&, i] {
          assert(worker->RunsTasksOnCurrentThread());
          ++releases[i];
        },
        [&, i](RenderCommit commit) {
          assert(i == count - 1 && ui->RunsTasksOnCurrentThread());
          survivor_sequence = commit.request_id;
        }));
    shells.back()->Load(instance, 390);
    if (i == 0 && measurement.entered.get_future().wait_for(std::chrono::seconds(5)) !=
                      std::future_status::ready) {
      std::abort();
    }
  }
  shells.erase(shells.begin(), shells.end() - 1);
  measurement.resume.set_value();
  ui->Until([&] { return survivor_sequence == 1; });
  shells.back()->UpdateData(R"({"title":"survived"})");
  ui->Until([&] { return survivor_sequence == 2; });
  shells.clear();
  bool drained = false;
  worker->Post([&] { ui->Post([&] { drained = true; }); });
  ui->Until([&] { return drained; });
  for (int released : releases) {
    assert(released == 1);
  }
}
}  // namespace

int main() {
  TestSharedWorkerClose();
  {
    auto ui = std::make_shared<ManualRunner>();
    int measures = 0;
    int errors = 0;
    int visuals = 0;
    Shell shell(
        TaskRunners::Create(ThreadStrategy::kAllOnUI, ui),
        [](void* context, const char*, float, int, float, int, float* w, float* h) {
          if (++*static_cast<int*>(context) > 1) {
            *w = 80;
            *h = 20;
          }
        },
        &measures, [] {}, [&](RenderCommit) { ++visuals; },
        [&](uint64_t, const std::string& error) {
          if (!error.empty()) {
            ++errors;
          }
        });
    shell.Load(instance, 300);
    shell.UpdateData(R"({"title":"recovered"})");
    ui->Until([&] { return visuals == 1; });
    assert(errors == 1 && measures >= 2);  // A later valid frame cannot erase a layout error.
    shell.Close();
  }
  {
    TemplateAssembler incremental;
    const char* bound =
        R"({"template":{"root":{"id":"root","type":"Column","children":[{"id":"label","type":"Text","props":{"text":"${data.title}"}},{"id":"button","type":"Button","props":{"text":"go","disabled":"${data.disabled}"},"events":{"press":{"action":"set","params":{"title":"clicked"}}}}]}},"data":{"title":"one","disabled":false,"unused":0}})";
    assert(incremental.Load(bound) == "{}");
    TemplateAssembler::RenderCache cache;
    int measures = 0;
    auto first = incremental.PrepareRender(390)(CountMeasure, &measures, cache);
    assert(first.find("one") != std::string::npos && measures == 1);
    const auto prepared = cache.prepared_layout_nodes;
    assert(incremental.UpdateData(R"({"unused":1})") == "{}");
    incremental.PrepareRender(390)(CountMeasure, &measures, cache);
    assert(measures == 1);  // Unrelated data never invalidates layout.
    assert(incremental.UpdateData(R"({"disabled":true})") == "{}");
    auto disabled = incremental.PrepareRender(390)(CountMeasure, &measures, cache);
    assert(measures == 1 && disabled.find("\"disabled\":true") != std::string::npos);
    assert(cache.prepared_layout_nodes == prepared && cache.layout_requests == 1);
    assert(incremental.UpdateData(R"({"title":"two"})") == "{}");
    auto changed = incremental.PrepareRender(390)(CountMeasure, &measures, cache);
    assert(measures == 2 && changed.find("two") != std::string::npos);
    assert(cache.prepared_layout_nodes ==
           prepared + 1);  // Only the changed text input is prepared.
    assert(changed.find("\"id\":\"label\"") != std::string::npos);
  }
  TemplateAssembler document_instance;
  assert(document_instance.Load(instance) == "{}");
  auto detached = document_instance.PrepareRender(390);
  assert(document_instance.UpdateData(R"({"title":"changed"})") == "{}");
  TemplateAssembler::RenderCache detached_cache;
  assert(detached(Measure, nullptr, detached_cache).find("initial") != std::string::npos);
  assert(detached(Measure, nullptr, detached_cache).find("already consumed") != std::string::npos);
  {
    auto ui = std::make_shared<ManualRunner>();
    std::vector<uint64_t> operations;
    int visuals = 0;
    std::string snapshot;
    Shell shell(
        TaskRunners::Create(ThreadStrategy::kAllOnUI, ui), nullptr, nullptr, [] {},
        [&](RenderCommit result) {
          ++visuals;
          snapshot = result.snapshot;
        },
        [&](uint64_t seq, const std::string& error) {
          assert(error.empty());
          operations.push_back(seq);
        },
        {}, true);
    shell.RegisterComponent(R"({"name":"BusinessBadge","props":{"label":"string"}})");
    ui->Until([&] { return operations.size() == 1; });
    assert(visuals == 0);  // Registration is not a render transaction.
    shell.Load(
        R"({"template":{"root":{"id":"badge","type":"BusinessBadge","props":{"label":"ready"},"style":{"height":24}}},"data":{}})",
        200);
    ui->Until([&] { return visuals == 1; });
    assert(snapshot.find("\"type\":\"BusinessBadge\"") != std::string::npos);
    shell.Close();
  }
  for (auto strategy : {ThreadStrategy::kAllOnUI, ThreadStrategy::kMostOnEngine,
                        ThreadStrategy::kPartOnLayout, ThreadStrategy::kMultiThreads}) {
    auto ui = std::make_shared<ManualRunner>();
    auto runners = TaskRunners::Create(strategy, ui);
    uint64_t last = 0;
    bool released = false;
    int callbacks = 0;
    size_t typed_creates = 0;
    size_t typed_text_updates = 0;
    std::vector<uint64_t> reported;
    std::string last_error;
    {
      Shell shell(
          runners, Measure, runners.layout.get(),
          [&] {
            assert(runners.layout->RunsTasksOnCurrentThread());
            ui->Post([&] { released = true; });
          },
          [&](RenderCommit commit) {
            assert(ui->RunsTasksOnCurrentThread());
            assert(commit.request_id > last);
            last = commit.request_id;
            ++callbacks;
            assert(commit.snapshot.find("error") == std::string::npos);
            for (const auto& mutation : commit.batch.mutations) {
              if (std::holds_alternative<CreateNode>(mutation)) {
                ++typed_creates;
              }
              if (const auto* property = std::get_if<SetProperty>(&mutation);
                  property && property->name == "text") {
                ++typed_text_updates;
              }
            }
            if (last == 3) {
              assert(commit.snapshot.find("changed") != std::string::npos);
            }
          },
          [&](uint64_t seq, const std::string& error) {
            assert(ui->RunsTasksOnCurrentThread());
            reported.push_back(seq);
            last_error = error;
          },
          {}, true);
      shell.Load(instance, 390);
      shell.UpdateData(R"({"title":"changed"})");
      shell.Resize(320);
      ui->Until([&] { return last == 3; });
      assert(typed_creates == 1 && typed_text_updates == 2);
      shell.Resize(0);
      ui->Until([&] { return last == 4; });
      assert((reported == std::vector<uint64_t>{1, 2, 3, 4}));
      assert(!last_error.empty());
      const int before = callbacks;
      shell.UpdateData(R"({"title":"cancelled"})");
      shell.Close();
      ui->Until([&] { return released; });
      bool drained = false;
      ui->Post([&] { drained = true; });
      ui->Until([&] { return drained; });
      assert(callbacks == before);
    }
    released = false;
    {
      Shell shell(
          runners, Measure, nullptr, [&] { ui->Post([&] { released = true; }); },
          [](RenderCommit) { assert(false); });
      shell.Close();
    }
    ui->Until([&] { return released; });
  }
  auto ui = std::make_shared<ManualRunner>();
  uint64_t applied = 0;
  UIOperationQueue queue(ui, [&](RenderCommit c) { applied = c.request_id; });
  queue.Submit({3, "", ""});
  queue.Submit({1, "", ""});
  ui->Until([&] { return applied == 3; });
  {
    std::deque<Task> frames;
    std::vector<std::string> delivered;
    UIOperationQueue vsync(
        ui, [&](RenderCommit c) { delivered.push_back(c.snapshot); },
        [&](Task task) { frames.push_back(std::move(task)); });
    const std::string one = R"({"revision":1,"height":20,"nodes":[{"id":"a","text":"one"}]})";
    const std::string intermediate =
        R"({"revision":2,"height":20,"nodes":[{"id":"a","text":"temporary"},{"id":"b","text":"discarded"}]})";
    const std::string latest = R"({"revision":3,"height":20,"nodes":[{"id":"a","text":"three"}]})";
    vsync.Submit({1, one, ""});
    assert(delivered.empty() && frames.empty());
    ui->Until([&] { return delivered.size() == 1; });
    assert(frames.empty());
    assert(delivered.size() == 1 && delivered[0] == one);
    vsync.Submit({2, intermediate, ""});
    vsync.Submit({3, latest, ""});
    assert(frames.size() == 1);
    auto frame = std::move(frames.front());
    frames.pop_front();
    frame();
    assert(delivered.size() == 2 && delivered[1] == latest);
    assert(delivered[1].find("three") != std::string::npos);
    assert(delivered[1].find("discarded") == std::string::npos);
    vsync.Submit({4, R"({"revision":4,"height":0,"nodes":[]})", ""});
    frame = std::move(frames.front());
    frames.pop_front();
    frame();
    assert(delivered.back().find("\"nodes\":[]") != std::string::npos);
  }
  std::cout << "PASS: four strategies, detached snapshots, ordered/coalesced commits, cancellation "
               "and owner-thread release\n";
}
