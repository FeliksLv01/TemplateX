#include <pthread.h>

#include <array>
#include <atomic>
#include <memory>
#include <utility>

#include <dispatch/dispatch.h>

#include "core/shell/prefetch_cache.h"
#include "core/shell/shell.h"
#include "platform/apple/templatex_swift.h"
#include "platform/common/callback_renderer.h"
#include "platform/common/render_batch.h"

namespace {
templatex::PrefetchCache& Prefetches() {
  static templatex::PrefetchCache cache;
  return cache;
}

TXAppleString Bytes(std::string_view text) {
  return {reinterpret_cast<const uint8_t*>(text.data()), text.size()};
}

// Property values are preorder records. Object members carry their own key.
void AppendValue(std::vector<TXAppleValue>& out, const templatex::Value& value,
                 std::string_view key = {}) {
  TXAppleValue record{};
  record.key = Bytes(key);
  auto append = [&](auto kind) {
    record.kind = kind;
    out.push_back(record);
  };
  value.Visit([&](std::monostate) { append(TXAppleNull); },
              [&](bool v) {
                record.number = v;
                append(TXAppleBool);
              },
              [&](double v) {
                record.number = v;
                append(TXAppleNumber);
              },
              [&](const std::string& v) {
                record.text = Bytes(v);
                append(TXAppleText);
              },
              [&](const templatex::Value::Array& items) {
                record.children = items.size();
                append(TXAppleArray);
                for (const auto& item : items) {
                  AppendValue(out, item);
                }
              },
              [&](const templatex::Value::Object& fields) {
                record.children = fields.size();
                append(TXAppleObject);
                for (const auto& [name, item] : fields) {
                  AppendValue(out, item, name);
                }
              });
}

bool ApplyBatch(const templatex::RenderBatch& batch, TXAppleApplyBatch apply, void* context) {
  using namespace templatex;
  std::vector<TXAppleOp> operations;
  std::vector<TXAppleValue> values;
  operations.reserve(batch.mutations.size());
  for (const auto& mutation : batch.mutations) {
    TXAppleOp op{};
    std::visit(Overloaded{[&](const CreateNode& m) {
                            op.id = Bytes(m.id);
                            op.kind = TXAppleCreate;
                            op.argument = m.type == ComponentType::kCustom
                                              ? Bytes(m.custom_type)
                                              : Bytes(ComponentName(m.type));
                          },
                          [&](const SetProperty& m) {
                            op.id = Bytes(m.id);
                            op.kind = TXAppleProperty;
                            op.argument = Bytes(m.name);
                            op.style = m.domain == PropertyDomain::kStyle;
                            op.hasValue = m.value.has_value();
                            op.index = values.size();
                            if (m.value) {
                              AppendValue(values, *m.value);
                            }
                          },
                          [&](const SetEvent& m) {
                            op.id = Bytes(m.id);
                            op.kind = TXAppleEvent;
                            op.argument = Bytes(m.handle);
                          },
                          [&](const InsertChild& m) {
                            op.id = Bytes(m.parent);
                            op.argument = Bytes(m.child);
                            op.kind = TXAppleInsert;
                            op.index = m.index;
                          },
                          [&](const RemoveChild& m) {
                            op.id = Bytes(m.parent);
                            op.argument = Bytes(m.child);
                            op.kind = TXAppleRemove;
                          },
                          [&](const DeleteNode& m) {
                            op.id = Bytes(m.id);
                            op.kind = TXAppleDelete;
                          },
                          [&](const SetRoot& m) {
                            op.id = Bytes(m.id);
                            op.kind = TXAppleRoot;
                          },
                          [&](const SetLayout& m) {
                            op.id = Bytes(m.id);
                            op.kind = TXAppleLayout;
                            op.x = m.x;
                            op.y = m.y;
                            op.width = m.width;
                            op.height = m.height;
                          },
                          [&](const SetRootSize& m) {
                            op.kind = TXAppleSize;
                            op.width = m.width;
                            op.height = m.height;
                          }},
               mutation);
    operations.push_back(op);
  }
  return apply(context, operations.data(), operations.size(), values.data(), values.size());
}

struct Context {
  void* value;
  TemplateXAppleCommit commit;
  TemplateXAppleOperation operation;
  TemplateXAppleRelease release;
  TemplateXAppleScheduleFrame frame;

  Context(void* v, TemplateXAppleCommit c, TemplateXAppleOperation o, TemplateXAppleRelease r,
          TemplateXAppleScheduleFrame f)
      : value(v), commit(c), operation(o), release(r), frame(f) {}

  Context(const Context&) = delete;

  Context(Context&& other) noexcept
      : value(other.value),
        commit(other.commit),
        operation(other.operation),
        release(std::exchange(other.release, nullptr)),
        frame(other.frame) {}

  ~Context() {
    try {
      if (release) {
        release(value);
      }
    } catch (...) {
    }
  }
};

bool PostToQueue(dispatch_queue_t queue, templatex::Task task) {
  auto* pending = new templatex::Task(std::move(task));
  dispatch_async_f(queue, pending, [](void* pointer) {
    std::unique_ptr<templatex::Task> owned(static_cast<templatex::Task*>(pointer));
    (*owned)();
  });
  return true;
}

class DispatchTaskRunner final : public templatex::TaskRunner {
 public:
  explicit DispatchTaskRunner(const char* label) {
    auto attr =
        dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0);
    queue_ = dispatch_queue_create(label, dispatch_queue_attr_make_with_autorelease_frequency(
                                              attr, DISPATCH_AUTORELEASE_FREQUENCY_WORK_ITEM));
    dispatch_queue_set_specific(queue_, this, this, nullptr);
  }

  ~DispatchTaskRunner() override { dispatch_release(queue_); }
  bool Post(templatex::Task task) override { return PostToQueue(queue_, std::move(task)); }
  bool RunsTasksOnCurrentThread() const override { return dispatch_get_specific(this) == this; }

 private:
  dispatch_queue_t queue_;
};

std::shared_ptr<templatex::TaskRunner> NextWorker() {
  static const std::array workers{std::make_shared<DispatchTaskRunner>("com.templatex.engine.0"),
                                  std::make_shared<DispatchTaskRunner>("com.templatex.engine.1")};
  static std::atomic_size_t next{0};
  return workers[next.fetch_add(1, std::memory_order_relaxed) % workers.size()];
}

class MainRunner final : public templatex::TaskRunner {
 public:
  bool Post(templatex::Task task) override {
    return PostToQueue(dispatch_get_main_queue(), std::move(task));
  }

  bool RunsTasksOnCurrentThread() const override { return pthread_main_np() != 0; }
};

struct Runtime {
  std::shared_ptr<Context> context;
  std::unique_ptr<templatex::Shell> shell;

  Runtime(std::shared_ptr<Context> retained_context, templatex::TextMeasureCallback measure,
          bool debug_snapshots, TemplateXAppleApply apply, TXAppleApplyBatch typed_apply,
          TXTypedTextMeasurer typed_measure = nullptr, TXAppleActions actions = nullptr)
      : context(std::move(retained_context)) {
    auto ui = std::make_shared<MainRunner>();
    auto worker = NextWorker();
    templatex::TaskRunners runners{ui, worker, worker};
    auto retained = context;
    auto renderer = std::make_shared<templatex::CallbackRenderer>(
        [retained, apply, typed_apply](const templatex::RenderBatch& batch) {
          if (typed_apply) {
            return ApplyBatch(batch, typed_apply, retained->value)
                       ? templatex::Status::Ok()
                       : templatex::Status::Internal("Apple renderer failed");
          }
          const auto payload = templatex::EncodeRenderBatch(batch);
          return apply && apply(retained->value, payload.c_str())
                     ? templatex::Status::Ok()
                     : templatex::Status::Internal("Apple renderer failed");
        });
    shell = std::make_unique<templatex::Shell>(
        runners, measure, context->value, [retained] {},
        [retained, debug_snapshots](templatex::RenderCommit result) {
          if (debug_snapshots) {
            retained->commit(retained->value, result.snapshot.c_str(),
                             result.operation_error.c_str());
          } else if (!result.snapshot.empty()) {
            retained->operation(retained->value, result.request_id, result.snapshot.c_str());
          }
        },
        [retained](uint64_t sequence, const std::string& error) {
          retained->operation(retained->value, sequence, error.c_str());
        },
        [retained](templatex::Task task) {
          auto* pending = new templatex::Task(std::move(task));
          retained->frame(
              retained->value,
              [](void* pointer) {
                std::unique_ptr<templatex::Task> owned(static_cast<templatex::Task*>(pointer));
                (*owned)();
              },
              pending);
        },
        debug_snapshots, debug_snapshots ? nullptr : renderer, typed_measure,
        [retained, actions](const std::string& batch) {
          if (actions) {
            actions(retained->value, batch.c_str());
          }
        });
  }
};

Runtime* Instance(void* handle) { return static_cast<Runtime*>(handle); }

template <typename Operation>
void Invoke(void* handle, Operation operation) noexcept {
  if (!handle) {
    return;
  }
  auto* runtime = Instance(handle);
  auto retained = runtime->context;
  try {
    operation(*runtime->shell);
  } catch (...) {
    try {
      runtime->shell->Close();
    } catch (...) {
    }
    try {
      retained->operation(retained->value, 0, "internal Apple engine failure; close this instance");
    } catch (...) {
    }
  }
}
}  // namespace

extern "C" void* TemplateXAppleAsyncCreate(void* context, templatex::TextMeasureCallback measure,
                                           TemplateXAppleCommit commit,
                                           TemplateXAppleOperation operation,
                                           TemplateXAppleRelease release,
                                           TemplateXAppleScheduleFrame frame, bool debug_snapshots,
                                           TemplateXAppleApply apply) {
  Context owned(context, commit, operation, release, frame);
  try {
    if (!commit || !operation || !frame || (!debug_snapshots && !apply)) {
      return nullptr;
    }
    return new Runtime(std::make_shared<Context>(std::move(owned)), measure, debug_snapshots, apply,
                       nullptr);
  } catch (...) {
    return nullptr;
  }
}

extern "C" void* TemplateXAppleAsyncCreateWithBatch(
    void* context, templatex::TextMeasureCallback measure, TemplateXAppleCommit commit,
    TemplateXAppleOperation operation, TemplateXAppleRelease release,
    TemplateXAppleScheduleFrame frame, bool debug_snapshots, TXAppleApplyBatch apply) {
  Context owned(context, commit, operation, release, frame);
  try {
    if (!commit || !operation || !frame || (!debug_snapshots && !apply)) {
      return nullptr;
    }
    return new Runtime(std::make_shared<Context>(std::move(owned)), measure, debug_snapshots,
                       nullptr, apply);
  } catch (...) {
    return nullptr;
  }
}

extern "C" void* TemplateXAppleAsyncCreateTyped(void* context, TXTypedTextMeasurer measure,
                                                TemplateXAppleCommit commit,
                                                TemplateXAppleOperation operation,
                                                TemplateXAppleRelease release,
                                                TemplateXAppleScheduleFrame frame,
                                                bool debug_snapshots, TXAppleApplyBatch apply) {
  return TemplateXAppleAsyncCreateTypedWithActions(context, measure, commit, operation, release,
                                                   frame, debug_snapshots, apply, nullptr);
}

extern "C" void* TemplateXAppleAsyncCreateTypedWithActions(
    void* context, TXTypedTextMeasurer measure, TemplateXAppleCommit commit,
    TemplateXAppleOperation operation, TemplateXAppleRelease release,
    TemplateXAppleScheduleFrame frame, bool debug_snapshots, TXAppleApplyBatch apply,
    TXAppleActions actions) {
  Context owned(context, commit, operation, release, frame);
  try {
    if (!commit || !operation || !frame || (!debug_snapshots && !apply)) {
      return nullptr;
    }
    return new Runtime(std::make_shared<Context>(std::move(owned)), nullptr, debug_snapshots,
                       nullptr, apply, measure, actions);
  } catch (...) {
    return nullptr;
  }
}

extern "C" uint64_t TXAppleReserveBinary(const char* key, const void* bytes, size_t size,
                                         const char* data) {
  try {
    if (!bytes || !data) {
      return 0;
    }
    auto id =
        templatex::PrefetchCache::BinaryIdentity({static_cast<const char*>(bytes), size}, data);
    return Prefetches().Reserve(templatex::PrefetchCache::Key(key ? key : "", id));
  } catch (...) {
    return 0;
  }
}

extern "C" bool TXApplePrepareBinary(const char* key, uint64_t ticket, const void* bytes,
                                     size_t size, const char* data, float width, size_t count,
                                     const char* theme, TXTypedTextMeasurer measure) {
  try {
    if (!ticket || !bytes || !data) {
      return false;
    }
    std::string input(static_cast<const char*>(bytes), size);
    auto id = templatex::PrefetchCache::BinaryIdentity(input, data);
    return Prefetches().PrepareBinary(templatex::PrefetchCache::Key(key ? key : "", id), ticket,
                                      std::move(input), data, width, count, theme ? theme : "",
                                      measure);
  } catch (...) {
    return false;
  }
}

extern "C" void TXAppleLoadBinary(void* handle, const char* key, const void* bytes, size_t size,
                                  const char* data, float width, bool prefetch) {
  Invoke(handle, [&](auto& shell) {
    std::string input(bytes ? static_cast<const char*>(bytes) : "", bytes ? size : 0);
    std::string business = data ? data : "";
    if (prefetch && input.size() >= 16) {
      auto id = templatex::PrefetchCache::BinaryIdentity(input, business);
      if (shell.Consume(Prefetches(), templatex::PrefetchCache::Key(key ? key : "", id), id,
                        width)) {
        return;
      }
    }
    shell.LoadBinary(std::move(input), std::move(business), width, 16);
  });
}

extern "C" uint64_t TXAppleReservePrefetch(const char* key, const char* json) {
  try {
    return Prefetches().Reserve(templatex::PrefetchCache::Key(key ? key : "", json ? json : ""));
  } catch (...) {
    return 0;
  }
}

extern "C" bool TXApplePrepare(const char* key, uint64_t ticket, const char* json, float width,
                               size_t count, const char* theme, TXTypedTextMeasurer measure) {
  try {
    if (!ticket || !json) {
      return false;
    }
    return Prefetches().Prepare(templatex::PrefetchCache::Key(key ? key : "", json), ticket, json,
                                width, count, theme ? theme : "", measure);
  } catch (...) {
    return false;
  }
}

extern "C" void TXAppleCancelPrefetch(const char* key) {
  try {
    if (key) {
      Prefetches().Cancel(templatex::PrefetchCache::Key(key, ""));
    }
  } catch (...) {
  }
}

extern "C" void TXAppleClearPrefetch() {
  try {
    Prefetches().Clear();
  } catch (...) {
  }
}

extern "C" void TXAppleLoadPrefetched(void* handle, const char* key, const char* json,
                                      float width) {
  Invoke(handle, [&](auto& shell) {
    std::string_view input = json ? json : "";
    if (!shell.Consume(Prefetches(), templatex::PrefetchCache::Key(key ? key : "", input), input,
                       width)) {
      shell.Load(std::string(input), width, 16);
    }
  });
}

extern "C" void TemplateXAppleAsyncLoad(void* handle, const char* json, float width) {
  // Cap speculative root cells. The assembler narrows this using known list dimensions.
  Invoke(handle, [&](auto& shell) { shell.Load(json ? json : "", width, 16); });
}

extern "C" void TemplateXAppleAsyncRegisterComponent(void* handle, const char* manifest) {
  Invoke(handle, [&](auto& shell) { shell.RegisterComponent(manifest ? manifest : ""); });
}

extern "C" void TemplateXAppleAsyncUpdateTheme(void* handle, const char* snapshot) {
  Invoke(handle, [&](auto& shell) { shell.UpdateTheme(snapshot ? snapshot : ""); });
}

extern "C" void TemplateXAppleAsyncListEdit(void* handle, const char* edit) {
  Invoke(handle, [&](auto& shell) { shell.ApplyListEdit(edit ? edit : ""); });
}

extern "C" void TemplateXAppleAsyncUpdate(void* handle, const char* patch) {
  Invoke(handle, [&](auto& shell) { shell.UpdateData(patch ? patch : ""); });
}

extern "C" void TemplateXAppleAsyncDispatch(void* handle, const char* event, const char* payload) {
  Invoke(handle,
         [&](auto& shell) { shell.Dispatch(event ? event : "", payload ? payload : "{}"); });
}

extern "C" void TemplateXAppleAsyncResize(void* handle, float width) {
  Invoke(handle, [&](auto& shell) { shell.Resize(width); });
}

extern "C" void TemplateXAppleAsyncSetListWindow(void* handle, const char* list_id, size_t first,
                                                 size_t count) {
  Invoke(handle, [&](auto& shell) { shell.SetListWindow(list_id ? list_id : "", first, count); });
}

extern "C" void TemplateXAppleAsyncDestroy(void* handle) { delete Instance(handle); }
