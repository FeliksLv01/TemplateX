# TemplateX 工程约定

- 使用中文沟通和记录，C++ 标识符与提交信息使用英文。
- 构建系统使用 GN + Ninja；每个模块保持独立 `BUILD.gn`，依赖只指向直接使用的 target。
- 公共头文件放在模块目录内，以 `templatex/...` 对外暴露的需求由发布阶段统一整理；当前源码从仓库根目录引用。
- C++ 使用 C++20、RAII 和明确所有权；异常不得跨 C、Objective-C++、JNI 或 WASM ABI。
- `core/` 不持有 UIView、Android View、DOM、网络凭证或宿主业务对象。
- 四端固定同一 Yoga 版本、配置和 JSON 属性映射；平台只实现测量与渲染。
- iOS Demo 使用 Swift + UIKit 与 Swift/C++ 互操作（platform/apple），不恢复 Objective-C++ 页面。窗口由 SceneDelegate 管理；Swift 调用集中在主线程隔离的 CardEngine，C ABI 保留给其他端。
- Android Demo 使用 Kotlin + 原生 View + JNI；静态 native 方法归入 platform/android/library 的 Runtime，不绑定 MainActivity，不增加 Java 中转。表达式观察面板只显示原文和核心结果，不在 Kotlin 执行表达式。
- 平台测量与 Runtime 封装放在 platform；当前纯文本使用 TextKit / StaticLayout / DOM，Yoga 消费其测量结果。详见 platform/README.md。
- 调度参考 Lynx Shell / Actor / TaskRunner，不引入 JS 线程。Android/iOS 使用后台 Engine/Layout + UI 提交，Web/Electron 使用 WASM 事件循环上的 kAllOnUI；四端 Demo 均接入 Shell。close 后仍须执行已排队的销毁任务，Android 禁止直接清空 Handler。
- 新增平台桥接时优先批量 API，不为每个节点或属性增加跨语言调用。
- 没有明确请求时不提交代码；commit message 使用英文 `feat/fix/chore/refactor(templatex.xxx): ...`。
