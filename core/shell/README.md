# Shell 与执行队列

2026-09-23：按用户确认参考 Lynx 的 Shell / Actor / TaskRunner / UI 提交分层，不引入 JS Runtime 或 JS 线程。Android、Apple、Web 与 Electron Demo 均已接入 Shell 的异步快照提交。

## 所有权与执行顺序

UI 调用 Shell → Engine Actor 串行处理模板、状态、事件及表达式 → 复制已求值 RenderTask → Layout Actor 执行平台测量与 Yoga → NativeFacade 在 UI 队列提交完整快照。

Engine Actor 独占 Card。Layout 不读取可变 Card；RenderTask 保存独立的组件树、属性、事件句柄与 revision。平台 Renderer 不执行表达式。事件参数仍在 Engine 队列处理该事件时读取状态，而非在渲染时缓存。

Actor 的实现对象在所属队列创建、使用和销毁。Close 立即关闭 mailbox，跳过未执行操作，并将销毁排入所属队列；正在执行的布局可以完成，但不得再回调已关闭的宿主。测量 context 的释放回调也在 Layout 队列执行，宿主必须保证 UI 消息循环存活到销毁任务排空。

| 策略 | UI | Engine | Layout |
|---|---|---|---|
| kAllOnUI | 主线程 | 主线程 | 主线程 |
| kMostOnEngine | 主线程 | 工作队列 A | 工作队列 A |
| kPartOnLayout | 主线程 | 主线程 | 工作队列 A |
| kMultiThreads | 主线程 | 工作队列 A | 工作队列 B |

队列不必对应三个物理线程。Android 与 Apple Demo 使用 kMostOnEngine，Engine/Layout 在同一个后台工作队列；WASM 使用 kAllOnUI，任务由浏览器事件循环异步排队，未创建 pthread 或 Worker。请求 WASM 的其他策略将返回无效 TaskRunners，调用者必须检查 valid()。浏览器宿主本身仍运行 JavaScript，但没有为引擎增设 JS 执行线程。

## 有意保留的差别与边界

- 参考本地 Lynx `60e55bc5873216ca602773d9d66c80380dc065a0` 的 `base/include/lynx_actor.h`、`core/base/threading/task_runner_manufactor.*`、`core/shell/README.md` 和 `lynx_ui_operation_queue.h`，并非复制完整 Lynx 运行时。
- Act 始终 FIFO 排队，包括同线程调用，避免同步重入；没有引入 ActSync、跨队列阻塞等待或 JS Actor。
- UI 队列只合并尚未提交的完整快照，不丢弃 Engine 中已接受的状态操作或事件。request_id 防止旧提交覆盖新提交。
- 当前合并粒度为 UI 事件循环，不是 VSync；没有优先级、延迟任务、增量 UI 指令和调度追踪。
- Android 使用 Handler，Apple 使用 dispatch_get_main_queue，Web/Electron 使用 Emscripten event loop 适配。UIKit 视图对象和 DOM 只在 UI 队列访问；Apple 后台测量每次创建独立的 TextKit 对象。
- 每个已处理的操作在 UI 队列单独触发 operation_result（成功为空字符串），与可合并的渲染快照分开。旧 RenderCommit.operation_error 字段暂保留给未接新回调的调用者；四端 Demo 使用独立结果回调，避免连续操作吞掉错误。关闭前已排队但尚未处理的操作会取消，因此这仍不是进程外业务 Action 的持久回执。

## 验证

`testing/shell_test.cc` 覆盖四种策略、快照隔离及重复布局、有序提交、错误状态、关闭取消、初始化前关闭与测量资源所属队列释放；host 与 ASan/UBSan 均通过。平台线程亲和性需要各端异步接入后另行验证。
