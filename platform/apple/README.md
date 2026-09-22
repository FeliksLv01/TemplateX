# Apple

该目录提供 Swift/C++ 互操作入口。`module.modulemap` 将 `templatex_swift.h`
作为 `TemplateXCore` 模块导入；Xcode 开启 `SWIFT_OBJC_INTEROP_MODE = objcxx`，
C++ 标准与核心统一为 C++20。当前已验证 iOS，尚未提供 macOS 原生 Renderer。

`templatex::Runtime` 使用 RAII 持有 Card，不暴露 Yoga、ANTLR 类型；Swift 直接调用
load/updateData/dispatch/render，输入与批量快照仍为 JSON，不经过 C ABI 或 Objective-C++。
返回的 `std::string` 按值拥有数据，Swift 立即转换为自己的 String/Data。
复制 facade 会共享同一 Card，调用必须串行；Demo 的 `@MainActor CardEngine` 封装该约束。
常规求值、校验错误由 Card 转为 JSON 错误，再映射为 Swift Error；不支持跨语言抛 C++ 异常。
当前接口不是完整生产级 RenderBatch，也不承诺内存耗尽时恢复。

内部布局协调类为 `templatex::LayoutRuntime`，不能与公开 Runtime 重名。
`testing/runtime_interop_test.cc` 同时引用两套接口，检查类型区分、共享所有权与析构；
该测试已通过 host 及 ASan/UBSan，避免跨翻译单元同名类型造成 ODR/析构冲突。

iOS 页面和 UIKit Renderer 位于 `examples/ios/App.swift`；桥接及类型化快照位于
`examples/ios/CardEngine.swift`。公共 C ABI 继续供 Android/JNI、Web/WASM 使用。
