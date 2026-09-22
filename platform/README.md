# 平台测量与接入

平台代码归属 SDK，而不是业务 Demo：

- Apple：`apple/swift` 中 CardEngine、NativeTextLayout、NativeTextView；Xcode 的 TemplateXApple 静态库模块供 Demo 引用，Swift 直接调用 C++ Runtime。
- Android：`android/library` 是独立 Android library，提供 Kotlin Runtime、NativeTextMeasurer、NativeTextView；JNI 名称对应 `com.templatex.android.Runtime`，不再绑定 MainActivity。
- Web/Electron：`web/runtime.ts` 管理 WASM 实例、测量探针和资源释放；Demo 的 engine.ts 只转导出。React 页面与整卡 Renderer 仍在 Demo。

文本通过 Yoga measure callback 返回原生排版尺寸：Apple 使用 TextKit（NSTextStorage / NSLayoutManager / NSTextContainer），Android 使用 StaticLayout，浏览器使用隐藏 DOM。测量和绘制使用相同字体、换行与行数设置；当前是相同排版路径，不是跨阶段复用同一个缓存产物。

参考 Lynx 同一提交的 `platform/darwin/ios/lynx/shadow_node/text/LynxTextShadowNode.m`、`LynxTextLayoutSpec.m`、`LynxTextLayoutManager.m` 和 Android `behavior/shadow/text/TextShadowNode.java`、`TextRenderer.java`。只落地当前纯文本能力，没有复制富文本、内嵌图片、baseline 对齐或完整缓存机制。

`fontSize`、`fontWeight`（400/700）、`maxLines` 已进入样式求值和快照；Text 不再默认固定高度。测量参数为已求值文本/样式、宽高及 Undefined/Exactly/AtMost 约束。Yoga 最终约束尺寸，平台失败通过非有限尺寸返回核心错误，异常不能跨 ABI。旧同步 Render 没有测量器时不支持自动高度 Text。

Android Runtime 和 Demo 已切到 Shell：load/updateData/dispatch/resize 入队，onSnapshot/onError 在 UI Handler 回调；Engine/Layout 使用同一后台队列。NativeTextMeasurer 只保存创建时的 density/scaledDensity，每次独立创建排版对象，不持有 Context/View。JNI 使用 JavaVM 在线程内获取 JNIEnv，global ref 保持桥接对象直到队列清理结束；close 清空宿主回调，但不移除 Handler 上的原生销毁任务。宿主必须在主线程 close，配置变化后重建 Runtime 以更新字体指标。

Apple Demo 的 AsyncCardEngine 使用 C++ Shell 与主队列适配，UI 回调收到完整快照后更新 UIKit；同步 CardEngine 保留给直接 Swift/C++ 调用及既有单元测试。Swift 桥接上下文由 C++ Actor 的生命周期共同持有，避免关闭后悬空测量指针。Web/Electron Demo 的 runtime.ts 使用 WASM Shell 的 kAllOnUI，DOM 探针在主事件循环完成测量；销毁时先关闭 Shell 再释放 JS 回调槽与探针。

Shell 为已处理操作提供独立于可合并快照的 UI 队列结果回调，四端 Demo 据此报告错误；关闭前未处理的输入会取消。UI 提交按事件循环合并，尚非 VSync。字体加载失效在 Web Demo 通过重新布局处理；字体缩放/缓存/复杂文字跨端视觉回归仍需补充。
