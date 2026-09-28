#include <jni.h>
#include <memory>
#include <string>
#include <thread>
#include "core/shell/shell.h"
#include "platform/common/render_batch.h"

namespace {
// JNIEnv is thread-local; only JavaVM and global references cross runners.
class Environment {
 public:
  explicit Environment(JavaVM* vm) : vm_(vm) {
    if (vm_->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_EDETACHED)
      attached_ = vm_->AttachCurrentThread(&env, nullptr) == JNI_OK;
  }
  ~Environment() { if (attached_) vm_->DetachCurrentThread(); }
  JNIEnv* env = nullptr;
 private:
  JavaVM* vm_; bool attached_ = false;
};
jbyteArray Bytes(JNIEnv* env, const std::string& text) {
  auto bytes = env->NewByteArray(text.size());
  if (bytes) env->SetByteArrayRegion(bytes, 0, text.size(), reinterpret_cast<const jbyte*>(text.data()));
  return bytes;
}
std::string Read(JNIEnv* env, jbyteArray bytes) {
  std::string value(env->GetArrayLength(bytes), '\0');
  env->GetByteArrayRegion(bytes, 0, value.size(), reinterpret_cast<jbyte*>(value.data()));
  return value;
}
struct Bridge {
  JavaVM* vm;
  jobject runtime;
  jmethodID post, frame, measure, commit, operation;
  Bridge(JNIEnv* env, jobject object) {
    env->GetJavaVM(&vm); runtime = env->NewGlobalRef(object);
    auto type = env->GetObjectClass(object);
    post = env->GetMethodID(type, "postTask", "(J)Z");
    frame = env->GetMethodID(type, "postFrameTask", "(J)Z");
    measure = env->GetMethodID(type, "measure", "([BFIFI)[F");
    commit = env->GetMethodID(type, "commit", "(J[B[B)V");
    operation = env->GetMethodID(type, "operation", "(J[B)V");
    env->DeleteLocalRef(type);
  }
  ~Bridge() { Environment scope(vm); if (scope.env) scope.env->DeleteGlobalRef(runtime); }
};
class MainRunner final : public templatex::TaskRunner {
 public:
  explicit MainRunner(std::shared_ptr<Bridge> bridge) : bridge_(std::move(bridge)) {}
  bool RunsTasksOnCurrentThread() const override { return owner_ == std::this_thread::get_id(); }
  bool Post(templatex::Task task) override {
    auto pending = std::make_unique<templatex::Task>(std::move(task));
    Environment scope(bridge_->vm); auto env = scope.env;
    if (!env) return false;
    auto accepted = env->CallBooleanMethod(bridge_->runtime, bridge_->post, reinterpret_cast<jlong>(pending.get()));
    if (env->ExceptionCheck()) { env->ExceptionClear(); return false; }
    if (!accepted) return false;
    pending.release(); return true;
  }
 private:
  std::shared_ptr<Bridge> bridge_;
  const std::thread::id owner_ = std::this_thread::get_id();
};
bool ScheduleFrame(const std::shared_ptr<Bridge>& bridge, templatex::Task task) {
  auto pending = std::make_unique<templatex::Task>(std::move(task));
  Environment scope(bridge->vm); auto env = scope.env;
  if (!env) return false;
  auto accepted = env->CallBooleanMethod(bridge->runtime, bridge->frame, reinterpret_cast<jlong>(pending.get()));
  if (env->ExceptionCheck()) { env->ExceptionClear(); return false; }
  if (!accepted) return false;
  pending.release(); return true;
}
templatex::Shell* Shell(jlong handle) { return reinterpret_cast<templatex::Shell*>(handle); }
}
extern "C" JNIEXPORT jlong JNICALL Java_com_templatex_android_Runtime_create(JNIEnv* env, jclass, jobject runtime, jboolean snapshot_compatibility) {
    auto bridge = std::make_shared<Bridge>(env, runtime);
    if (env->ExceptionCheck() || !bridge->runtime || !bridge->post || !bridge->frame || !bridge->measure || !bridge->commit || !bridge->operation) return 0;
    auto ui = std::make_shared<MainRunner>(bridge);
    auto runners = templatex::TaskRunners::Create(templatex::ThreadStrategy::kMostOnEngine, ui);
    return reinterpret_cast<jlong>(new templatex::Shell(runners,
      [](void* context, const char* json, float w, int wm, float h, int hm, float* ow, float* oh) {
        auto& bridge = *static_cast<Bridge*>(context);
        Environment scope(bridge.vm); auto env = scope.env;
        if (!env) return;
        auto input = Bytes(env, json);
        auto result = input ? static_cast<jfloatArray>(env->CallObjectMethod(bridge.runtime, bridge.measure, input, w, wm, h, hm)) : nullptr;
        if (!env->ExceptionCheck() && result && env->GetArrayLength(result) == 2) {
          float size[2]; env->GetFloatArrayRegion(result, 0, 2, size); *ow = size[0]; *oh = size[1];
        }
        // Failure leaves NaN outputs, never a pending Java exception on the worker.
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (input) env->DeleteLocalRef(input);
        if (result) env->DeleteLocalRef(result);
      }, bridge.get(), [bridge] {}, [bridge, snapshot_compatibility](templatex::RenderCommit commit) {
        Environment scope(bridge->vm); auto env = scope.env;
        if (!env) return;
        auto snapshot = Bytes(env, snapshot_compatibility ? commit.snapshot : templatex::EncodeRenderBatch(commit.batch));
        auto error = Bytes(env, snapshot_compatibility ? commit.operation_error : commit.snapshot);
        if (snapshot && error) env->CallVoidMethod(bridge->runtime, bridge->commit, static_cast<jlong>(commit.request_id), snapshot, error);
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (snapshot) env->DeleteLocalRef(snapshot);
        if (error) env->DeleteLocalRef(error);
      }, [bridge](uint64_t sequence, const std::string& error) {
        Environment scope(bridge->vm); auto env = scope.env;
        if (!env) return;
        auto bytes = Bytes(env, error);
        if (bytes) env->CallVoidMethod(bridge->runtime, bridge->operation, static_cast<jlong>(sequence), bytes);
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (bytes) env->DeleteLocalRef(bytes);
      }, [bridge](templatex::Task task) {
        ScheduleFrame(bridge, std::move(task));
      }, snapshot_compatibility));
}
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_runTask(JNIEnv*, jclass, jlong pointer) {
  std::unique_ptr<templatex::Task> task(reinterpret_cast<templatex::Task*>(pointer));
  (*task)();
}
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_destroy(JNIEnv*, jclass, jlong handle) { delete Shell(handle); }
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_load(JNIEnv* env, jclass, jlong handle, jbyteArray input, jfloat width) {
  Shell(handle)->Load(Read(env, input), width);
}
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_registerComponent(JNIEnv* env, jclass, jlong handle, jbyteArray input) {
  Shell(handle)->RegisterComponent(Read(env, input));
}
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_dispatch(JNIEnv* env, jclass, jlong handle, jbyteArray event, jbyteArray payload) {
  Shell(handle)->Dispatch(Read(env, event), Read(env, payload));
}
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_update(JNIEnv* env, jclass, jlong handle, jbyteArray input) {
  Shell(handle)->UpdateData(Read(env, input));
}
extern "C" JNIEXPORT void JNICALL Java_com_templatex_android_Runtime_resize(JNIEnv*, jclass, jlong handle, jfloat width) { Shell(handle)->Resize(width); }
