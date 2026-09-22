#include "core/shell/shell.h"
#include "core/document/card.h"
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

using namespace templatex;
class ManualRunner final : public TaskRunner {
 public:
  bool Post(Task task) override {
    { std::lock_guard lock(mutex_); tasks_.push_back(std::move(task)); }
    cv_.notify_one(); return true;
  }
  bool RunsTasksOnCurrentThread() const override { return owner_ == std::this_thread::get_id(); }
  void Until(std::function<bool()> done) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!done()) {
      Task task;
      {
        std::unique_lock lock(mutex_);
        if (!cv_.wait_until(lock, deadline, [&] { return !tasks_.empty(); })) { assert(done()); return; }
        task = std::move(tasks_.front()); tasks_.pop_front();
      }
      task();
    }
  }
 private:
  std::thread::id owner_ = std::this_thread::get_id();
  std::mutex mutex_; std::condition_variable cv_; std::deque<Task> tasks_;
};
const char* document = R"({"template":{"root":{"id":"label","type":"Text","props":{"text":"${data.title}"}}},"data":{"title":"initial"}})";
void Measure(void* context, const char*, float, int, float, int, float* w, float* h) {
  if (context) assert(static_cast<TaskRunner*>(context)->RunsTasksOnCurrentThread());
  *w = 80; *h = 20;
}
int main() {
  Card card; assert(card.Load(document) == "{}");
  auto detached = card.PrepareRender(390);
  assert(card.UpdateData(R"({"title":"changed"})") == "{}");
  assert(detached(Measure, nullptr).find("initial") != std::string::npos);
  assert(detached(Measure, nullptr) == detached(Measure, nullptr));
  for (auto strategy : {ThreadStrategy::kAllOnUI, ThreadStrategy::kMostOnEngine,
                        ThreadStrategy::kPartOnLayout, ThreadStrategy::kMultiThreads}) {
    auto ui = std::make_shared<ManualRunner>();
    auto runners = TaskRunners::Create(strategy, ui);
    uint64_t last = 0; bool released = false; int callbacks = 0;
    std::vector<uint64_t> reported; std::string last_error;
    {
      Shell shell(runners, Measure, runners.layout.get(), [&] {
        assert(runners.layout->RunsTasksOnCurrentThread());
        ui->Post([&] { released = true; });
      }, [&](RenderCommit commit) {
        assert(ui->RunsTasksOnCurrentThread()); assert(commit.request_id > last);
        last = commit.request_id; ++callbacks;
        assert(commit.snapshot.find("error") == std::string::npos);
        if (last == 3) assert(commit.snapshot.find("changed") != std::string::npos);
      }, [&](uint64_t seq, const std::string& error) {
        assert(ui->RunsTasksOnCurrentThread());
        reported.push_back(seq); last_error = error;
      });
      shell.Load(document, 390); shell.UpdateData(R"({"title":"changed"})"); shell.Resize(320);
      ui->Until([&] { return last == 3; });
      shell.Resize(0); ui->Until([&] { return last == 4; });
      assert((reported == std::vector<uint64_t>{1, 2, 3, 4}));
      assert(!last_error.empty());
      const int before = callbacks;
      shell.UpdateData(R"({"title":"cancelled"})"); shell.Close();
      ui->Until([&] { return released; });
      bool drained = false; ui->Post([&] { drained = true; }); ui->Until([&] { return drained; });
      assert(callbacks == before);
    }
    released = false;
    {
      Shell shell(runners, Measure, nullptr, [&] { ui->Post([&] { released = true; }); }, [](RenderCommit) { assert(false); });
      shell.Close();
    }
    ui->Until([&] { return released; });
  }
  auto ui = std::make_shared<ManualRunner>(); uint64_t applied = 0;
  UIOperationQueue queue(ui, [&](RenderCommit c) { applied = c.request_id; });
  queue.Submit({3, "", ""}); queue.Submit({1, "", ""});
  ui->Until([&] { return applied == 3; });
  std::cout << "PASS: four strategies, detached snapshots, ordered/coalesced commits, cancellation and owner-thread release\n";
}
