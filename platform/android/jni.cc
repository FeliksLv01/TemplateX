#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <thread>

#include <jni.h>

#include "core/shell/prefetch_cache.h"
#include "core/shell/shell.h"
#include "platform/android/render_parcel.h"
#include "platform/common/callback_renderer.h"
#include "platform/common/templatex_c_api.h"
#include "platform/common/templatex_logging.h"

namespace {
// JNIEnv is thread-local; only JavaVM and global references cross runners.
// Only the process-wide logger can be called by a foreign native thread.
class LogEnvironment {
 public:
  explicit LogEnvironment(JavaVM* vm) : vm_(vm) {
    if (vm_->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_EDETACHED) {
      attached_ = vm_->AttachCurrentThread(&env, nullptr) == JNI_OK;
    }
  }

  ~LogEnvironment() {
    if (attached_) {
      vm_->DetachCurrentThread();
    }
  }

  JNIEnv* env = nullptr;

 private:
  JavaVM* vm_;
  bool attached_ = false;
};

JNIEnv* CurrentEnv(JavaVM* vm) {
  JNIEnv* env = nullptr;
  return vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK ? env : nullptr;
}

struct Methods {
  JavaVM* vm{};
  jclass engine{};
  jclass log{};
  jclass failure{};
  jmethodID post{};
  jmethodID post_worker{};
  jmethodID is_worker{};
  jmethodID frame{};
  jmethodID measure{};
  jmethodID commit{};
  jmethodID operation{};
  jmethodID actions{};
  jmethodID apply_batch{};
  jmethodID on_log{};
};

Methods methods;
templatex::PrefetchCache prefetches;

struct LogSink {
  JavaVM* vm;
  jobject object;
  jmethodID method;

  ~LogSink() {
    LogEnvironment scope(vm);
    if (scope.env) {
      scope.env->DeleteGlobalRef(object);
    }
  }

  static void Release(void* context) { delete static_cast<LogSink*>(context); }

  static void Emit(void* context, int level, const char* message, size_t length) {
    auto& sink = *static_cast<LogSink*>(context);
    LogEnvironment scope(sink.vm);
    auto env = scope.env;
    // Never erase an exception that was pending before entering the logger.
    if (!env || env->ExceptionCheck() ||
        length > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
      return;
    }
    auto bytes = env->NewByteArray(static_cast<jsize>(length));
    if (bytes) {
      if (length) {
        env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(length),
                                reinterpret_cast<const jbyte*>(message));
      }
      if (!env->ExceptionCheck()) {
        env->CallVoidMethod(sink.object, sink.method, level, bytes);
      }
      env->DeleteLocalRef(bytes);
    }
    // A host logging failure must not poison the worker's next JNI operation.
    // Do not log it recursively or create a second reporting channel.
    if (env->ExceptionCheck()) {
      env->ExceptionClear();
    }
  }
};

jbyteArray Bytes(JNIEnv* env, std::string_view text) {
  if (env->ExceptionCheck()) {
    return nullptr;
  }
  if (text.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
    throw std::length_error("JNI payload too large");
  }
  auto bytes = env->NewByteArray(text.size());
  if (bytes) {
    env->SetByteArrayRegion(bytes, 0, text.size(), reinterpret_cast<const jbyte*>(text.data()));
  }
  return bytes;
}

std::string Read(JNIEnv* env, jbyteArray bytes) {
  if (!bytes || env->ExceptionCheck()) {
    throw std::invalid_argument("invalid JNI input");
  }
  std::string value(env->GetArrayLength(bytes), '\0');
  env->GetByteArrayRegion(bytes, 0, value.size(), reinterpret_cast<jbyte*>(value.data()));
  if (env->ExceptionCheck()) {
    throw std::runtime_error("JNI input read failed");
  }
  return value;
}

void ReportFailure(JNIEnv* env) noexcept {
  if (env->ExceptionCheck()) {
    return;
  }
  env->ThrowNew(methods.failure, "internal native engine failure; close this instance");
}

struct Bridge {
  JavaVM* vm = methods.vm;
  jobject runtime;

  Bridge(JNIEnv* env, jobject object) : runtime(env->NewGlobalRef(object)) {}

  ~Bridge() {
    if (auto env = CurrentEnv(vm)) {
      env->DeleteGlobalRef(runtime);
    }
  }
};

void Measure(void* context, const TXTextMeasureSpec* spec, float width, int mode, float, int,
             float* out_width, float* out_height) noexcept {
  auto env = CurrentEnv(methods.vm);
  if (!env || spec->text_length > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
    return;
  }
  auto text = Bytes(env, {spec->text, spec->text_length});
  auto runtime = context ? static_cast<Bridge*>(context)->runtime : nullptr;
  auto result =
      text && !env->ExceptionCheck()
          ? static_cast<jfloatArray>(env->CallStaticObjectMethod(
                methods.engine, methods.measure, runtime, text, spec->font_size, spec->font_weight,
                spec->max_lines, static_cast<jint>(spec->text_align), spec->line_height,
                spec->letter_spacing, width, mode, static_cast<jboolean>(spec->rich)))
          : nullptr;
  if (!env->ExceptionCheck() && result && env->GetArrayLength(result) == 2) {
    float size[2];
    env->GetFloatArrayRegion(result, 0, 2, size);
    if (!env->ExceptionCheck()) {
      *out_width = size[0];
      *out_height = size[1];
    }
  }
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
  }
  if (text) {
    env->DeleteLocalRef(text);
  }
  if (result) {
    env->DeleteLocalRef(result);
  }
}

// Distinct function identity prevents consuming a standard-density prefetched layout on another
// display.
void MeasureDisplay(void* context, const TXTextMeasureSpec* spec, float w, int wm, float h, int hm,
                    float* ow, float* oh) {
  Measure(context, spec, w, wm, h, hm, ow, oh);
}

bool PostToHandler(const std::shared_ptr<Bridge>& bridge, jmethodID method, templatex::Task task) {
  auto pending = std::make_unique<templatex::Task>(std::move(task));
  auto env = CurrentEnv(bridge->vm);
  if (!env) {
    return false;
  }
  auto accepted =
      env->CallBooleanMethod(bridge->runtime, method, reinterpret_cast<jlong>(pending.get()));
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    return false;
  }
  if (!accepted) {
    return false;
  }
  pending.release();
  return true;
}

class MainRunner final : public templatex::TaskRunner {
 public:
  explicit MainRunner(std::shared_ptr<Bridge> bridge) : bridge_(std::move(bridge)) {}

  bool RunsTasksOnCurrentThread() const override { return owner_ == std::this_thread::get_id(); }

  bool Post(templatex::Task task) override {
    return PostToHandler(bridge_, methods.post, std::move(task));
  }

 private:
  std::shared_ptr<Bridge> bridge_;
  const std::thread::id owner_ = std::this_thread::get_id();
};

class AndroidWorkerTaskRunner final : public templatex::TaskRunner {
 public:
  explicit AndroidWorkerTaskRunner(std::shared_ptr<Bridge> bridge) : bridge_(std::move(bridge)) {}

  bool Post(templatex::Task task) override {
    return PostToHandler(bridge_, methods.post_worker, std::move(task));
  }

  bool RunsTasksOnCurrentThread() const override {
    auto env = CurrentEnv(bridge_->vm);
    return env && env->CallBooleanMethod(bridge_->runtime, methods.is_worker);
  }

 private:
  std::shared_ptr<Bridge> bridge_;
};

templatex::Shell* Shell(jlong handle) { return reinterpret_cast<templatex::Shell*>(handle); }
}  // namespace

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
  JNIEnv* env{};
  if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
    return JNI_ERR;
  }
  methods.vm = vm;
  auto retain = [&](const char* name) -> jclass {
    auto local = env->FindClass(name);
    if (!local) {
      return nullptr;
    }
    auto global = static_cast<jclass>(env->NewGlobalRef(local));
    env->DeleteLocalRef(local);
    return global;
  };
  if (!(methods.engine = retain("com/templatex/android/TemplateEngine")) ||
      !(methods.log = retain("com/templatex/android/TemplateEngine$LogSink")) ||
      !(methods.failure = retain("java/lang/IllegalStateException"))) {
    return JNI_ERR;
  }
  auto method = [&](const char* name, const char* descriptor) {
    return env->GetMethodID(methods.engine, name, descriptor);
  };
  if (!(methods.post = method("postTask", "(J)Z")) ||
      !(methods.post_worker = method("postWorkerTask", "(J)Z")) ||
      !(methods.is_worker = method("isWorkerThread", "()Z")) ||
      !(methods.frame = method("postFrameTask", "(J)Z")) ||
      !(methods.measure = env->GetStaticMethodID(
            methods.engine, "measure", "(Lcom/templatex/android/TemplateEngine;[BFIIIFFFIZ)[F")) ||
      !(methods.commit = method("commit", "(J[B[B)V")) ||
      !(methods.actions = method("actions", "([B)V")) ||
      !(methods.operation = method("operation", "(J[B)V")) ||
      !(methods.apply_batch = method("applyBatch", "(Ljava/nio/ByteBuffer;)Z")) ||
      !(methods.on_log = env->GetMethodID(methods.log, "onLog", "(I[B)V"))) {
    return JNI_ERR;
  }
  return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_templatex_android_TemplateEngine_setLogSink(JNIEnv* env, jclass, jobject object) {
  if (!object) {
    return TemplateXSetLogCallback(nullptr, nullptr, nullptr) != 0;
  }
  auto retained = env->NewGlobalRef(object);
  if (!retained) {
    return JNI_FALSE;
  }
  auto sink = new (std::nothrow) LogSink{methods.vm, retained, methods.on_log};
  if (!sink) {
    env->DeleteGlobalRef(retained);
    return JNI_FALSE;
  }
  // The common boundary owns sink even if registration fails.
  return TemplateXSetLogCallback(sink, LogSink::Emit, LogSink::Release) != 0;
}

extern "C" JNIEXPORT jlong JNICALL Java_com_templatex_android_TemplateEngine_create(
    JNIEnv* env, jclass, jobject runtime, jboolean debug_snapshots, jboolean standard_density) try {
  auto bridge = std::make_shared<Bridge>(env, runtime);
  if (!bridge->runtime) {
    return 0;
  }
  auto ui = std::make_shared<MainRunner>(bridge);
  auto worker = std::make_shared<AndroidWorkerTaskRunner>(bridge);
  templatex::TaskRunners runners{ui, worker, worker};
  auto renderer =
      std::make_shared<templatex::CallbackRenderer>([bridge](const templatex::RenderBatch& batch) {
        auto env = CurrentEnv(bridge->vm);
        if (!env) {
          return templatex::Status::Internal("JNI renderer thread unavailable");
        }
        uint8_t empty_buffer = 0;
        templatex::android::RenderParcel parcel(batch);
        if (parcel.bytes.size() > std::numeric_limits<jint>::max()) {
          return templatex::Status::Internal("Android render batch too large");
        }
        auto bytes = env->NewDirectByteBuffer(
            parcel.bytes.empty() ? &empty_buffer : parcel.bytes.data(), parcel.bytes.size());
        const bool ok = bytes && !env->ExceptionCheck() &&
                        env->CallBooleanMethod(bridge->runtime, methods.apply_batch, bytes);
        const bool failed = env->ExceptionCheck();
        if (failed) {
          env->ExceptionClear();
        }
        if (bytes) {
          env->DeleteLocalRef(bytes);
        }
        return ok && !failed ? templatex::Status::Ok()
                             : templatex::Status::Internal("Android renderer failed");
      });
  return reinterpret_cast<jlong>(new templatex::Shell(
      runners, nullptr, standard_density ? nullptr : bridge.get(), [bridge] {},
      [bridge, debug_snapshots](templatex::RenderCommit commit) {
        auto env = CurrentEnv(bridge->vm);
        if (!env) {
          return;
        }
        if (!debug_snapshots) {
          if (!commit.snapshot.empty()) {
            auto error = Bytes(env, commit.snapshot);
            if (error) {
              env->CallVoidMethod(bridge->runtime, methods.operation,
                                  static_cast<jlong>(commit.request_id), error);
            }
            if (env->ExceptionCheck()) {
              env->ExceptionClear();
            }
            if (error) {
              env->DeleteLocalRef(error);
            }
          }
          return;
        }
        auto snapshot = Bytes(env, commit.snapshot);
        auto error = Bytes(env, commit.operation_error);
        if (snapshot && error) {
          env->CallVoidMethod(bridge->runtime, methods.commit,
                              static_cast<jlong>(commit.request_id), snapshot, error);
        }
        if (env->ExceptionCheck()) {
          env->ExceptionClear();
        }
        if (snapshot) {
          env->DeleteLocalRef(snapshot);
        }
        if (error) {
          env->DeleteLocalRef(error);
        }
      },
      [bridge](uint64_t sequence, const std::string& error) {
        auto env = CurrentEnv(bridge->vm);
        if (!env) {
          return;
        }
        auto bytes = Bytes(env, error);
        if (bytes) {
          env->CallVoidMethod(bridge->runtime, methods.operation, static_cast<jlong>(sequence),
                              bytes);
        }
        if (env->ExceptionCheck()) {
          env->ExceptionClear();
        }
        if (bytes) {
          env->DeleteLocalRef(bytes);
        }
      },
      [bridge](templatex::Task task) {
        if (!PostToHandler(bridge, methods.frame, std::move(task))) {
          throw std::runtime_error("Android UI rejected frame task");
        }
      },
      debug_snapshots, debug_snapshots ? nullptr : renderer,
      standard_density ? Measure : MeasureDisplay,
      [bridge](const std::string& batch) {
        auto env = CurrentEnv(bridge->vm);
        if (!env) {
          return;
        }
        auto bytes = Bytes(env, batch);
        if (bytes) {
          env->CallVoidMethod(bridge->runtime, methods.actions, bytes);
          env->DeleteLocalRef(bytes);
        }
        if (env->ExceptionCheck()) {
          env->ExceptionClear();
        }
      }));
} catch (...) {
  ReportFailure(env);
  return 0;
}

extern "C" JNIEXPORT void JNICALL
Java_com_templatex_android_TemplateEngine_runTask(JNIEnv* env, jclass, jlong pointer) try {
  std::unique_ptr<templatex::Task> task(reinterpret_cast<templatex::Task*>(pointer));
  if (task) {
    (*task)();
  }
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_destroy(JNIEnv*, jclass,
                                                                                    jlong handle) {
  delete Shell(handle);
}

extern "C" JNIEXPORT jlong JNICALL Java_com_templatex_android_TemplateEngine_a2uiCreate(JNIEnv*,
                                                                                        jclass) {
  return reinterpret_cast<jlong>(TemplateXA2UICreate());
}

extern "C" JNIEXPORT void JNICALL
Java_com_templatex_android_TemplateEngine_a2uiDestroy(JNIEnv*, jclass, jlong handle) {
  TemplateXA2UIDestroy(reinterpret_cast<TemplateXA2UIProcessor*>(handle));
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_com_templatex_android_TemplateEngine_a2uiApply(
    JNIEnv* env, jclass, jlong handle, jbyteArray message) try {
  return Bytes(env, TemplateXA2UIApply(reinterpret_cast<TemplateXA2UIProcessor*>(handle),
                                       Read(env, message).c_str()));
} catch (...) {
  ReportFailure(env);
  return nullptr;
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_com_templatex_android_TemplateEngine_a2uiEvent(
    JNIEnv* env, jclass, jlong handle, jbyteArray id) try {
  return Bytes(env, TemplateXA2UIEvent(reinterpret_cast<TemplateXA2UIProcessor*>(handle),
                                       Read(env, id).c_str()));
} catch (...) {
  ReportFailure(env);
  return nullptr;
}

extern "C" JNIEXPORT void JNICALL
Java_com_templatex_android_TemplateEngine_load(JNIEnv* env, jclass, jlong handle, jbyteArray input,
                                               jbyteArray data, jfloat width, jbyteArray key) try {
  auto bytes = Read(env, input);
  auto business = data ? Read(env, data) : std::string();
  if (key) {
    auto id = data ? templatex::PrefetchCache::BinaryIdentity(bytes, business) : bytes;
    if (Shell(handle)->Consume(prefetches, Read(env, key), id, width)) {
      return;
    }
  }
  if (data) {
    Shell(handle)->LoadBinary(std::move(bytes), std::move(business), width);
  } else {
    Shell(handle)->Load(std::move(bytes), width);
  }
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_registerComponent(
    JNIEnv* env, jclass, jlong handle, jbyteArray input) try {
  Shell(handle)->RegisterComponent(Read(env, input));
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_dispatch(
    JNIEnv* env, jclass, jlong handle, jbyteArray event, jbyteArray payload) try {
  Shell(handle)->Dispatch(Read(env, event), Read(env, payload));
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_updateTheme(
    JNIEnv* env, jclass, jlong handle, jbyteArray input) try {
  Shell(handle)->UpdateTheme(Read(env, input));
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_update(
    JNIEnv* env, jclass, jlong handle, jbyteArray input) try {
  Shell(handle)->UpdateData(Read(env, input));
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_setListWindow(
    JNIEnv* env, jclass, jlong handle, jbyteArray id, jint first, jint count) try {
  if (first < 0 || count < 0) {
    return;
  }
  Shell(handle)->SetListWindow(Read(env, id), static_cast<size_t>(first),
                               static_cast<size_t>(count));
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_TemplateEngine_resize(
    JNIEnv* env, jclass, jlong handle, jfloat width) try {
  Shell(handle)->Resize(width);
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_templatex_android_TemplateEngine_reservePrefetch(JNIEnv* env, jclass, jbyteArray key) try {
  return prefetches.Reserve(Read(env, key));
} catch (...) {
  ReportFailure(env);
  return 0;
}

extern "C" JNIEXPORT jboolean JNICALL Java_com_templatex_android_TemplateEngine_preparePrefetch(
    JNIEnv* env, jclass, jbyteArray key, jlong ticket, jbyteArray input, jbyteArray data,
    jfloat width, jint count, jbyteArray theme) try {
  if (count < 0) {
    return false;
  }
  if (data) {
    return prefetches.PrepareBinary(Read(env, key), ticket, Read(env, input), Read(env, data),
                                    width, count, Read(env, theme), Measure);
  }
  return prefetches.Prepare(Read(env, key), ticket, Read(env, input), width, count,
                            Read(env, theme), Measure);
} catch (...) {
  ReportFailure(env);
  return false;
}

extern "C" JNIEXPORT void JNICALL
Java_com_templatex_android_TemplateEngine_cancelPrefetch(JNIEnv* env, jclass, jbyteArray key) try {
  prefetches.Cancel(Read(env, key));
} catch (...) {
  ReportFailure(env);
}

extern "C" JNIEXPORT void JNICALL
Java_com_templatex_android_TemplateEngine_clearPrefetch(JNIEnv* env, jclass) try {
  prefetches.Clear();
} catch (...) {
  ReportFailure(env);
}
