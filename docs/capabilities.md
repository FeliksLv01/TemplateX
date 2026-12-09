# TemplateX 能力全景手册（V2）

TemplateX 是一个基于 **C++20 核心** 的跨平台动态 UI 引擎（覆盖 **iOS / Android / Web / Electron**）。它采用 **“双入口（JSON + `.txb` 二进制）、单内核（零依赖表达式解析 + 路径级局部刷新 + Yoga 布局 + C++ View Flattening + 零拷贝平台批处理）”** 架构，适用于信息流卡片、复杂动态页、长列表与 A2UI 流式界面。

---

## 1. 核心架构与性能特性

| 模块 | 实现与特点 |
|---|---|
| **双入口模板** | 支持服务端直接下发 **JSON 模板**，也支持通过离线 CLI `templatex_compiler` 编译为自研小端序 **`.txb`（`TXB1`）二进制模板**；客户端支持按 hash 落盘缓存并在 `catalog_hash` 不匹配或缓存损坏时自动降级回 JSON 重编。 |
| **零依赖表达式引擎** | 手写 C++ 递归下降解析器（遵循 [TemplateXExpression.g4](../core/expression/TemplateXExpression.g4)），不依赖 ANTLR4 / Java；支持三元、空合并 `??`、逻辑/比较/算术、可选链 `?.` / `?.[...]`、内置函数，并具备严格步数/AST/深度预算保护。 |
| **路径级局部刷新** | `DependencyIndex` 记录每个绑定读取的精确数据路径；`updateData` 仅重算受影响节点，通过 `UpdateScope` 区分 `kPaint / kMeasure / kLayout / kStructure`；未变化节点由 `FlattenedDiff` O(1) 跳过，原地保留原生 `View`（图片不闪动）。 |
| **O(1) 虚拟长列表** | `List`（`cells` 模式）按可见视口按需构建窗口；`StateStore::EditRow` 与 `applyListEdit` 维护 `key -> index` 哈希索引，单行替换 O(1) 就地更新并仅重算目标行，头部插入自动保持滚动锚点与原 Cell 身份。 |
| **C++ View Flattening** | 在 Yoga 布局完成后自动压平无背景/边框/圆角/阴影/事件/禁用的纯布局容器（`View`/`Row`/`Column`），带越界裁剪、阴影裁剪、虚列表行根与滚动内容根保护；典型卡片减少 23%–47% 平台视图、减少 77%–87% 渲染指令。 |
| **零拷贝平台桥接** | **iOS**：直接消费借用 C++ `TXAppleOp[]` / `TXAppleValue[]` 直写 UIKit；**Android**：通过 `DirectByteBuffer`（`RenderParcel`）+ 缓存 JNI `jclass/jmethodID` 一次回调交付整批操作，主线程零 JSON 编解码。 |
| **强类型文本测量 + LRU** | C++ 通过纯 C 结构体 `TXTextMeasureSpec` 直传文本与排版参数；iOS（零拷贝哈希 + `memcmp`）与 Android（`StaticLayout` 复用）均内置线程安全 512 项 LRU 缓存。 |
| **组件级 View 复用池** | iOS 与 Android 均对高频原生组件（容器、文本、图片、Card）维护每类上限 32 个的回收池，回收前完整重置视觉、内容、手势与无障碍状态。 |
| **无视图异步预取** | `TemplatePrefetcher` 在独立后台串行队列（单批上限 20 项、20 项有界 LRU 缓存）提前完成解析、绑定、布局、展平与首帧批次；上屏时 `TemplateView` 主线程零等待同步消费。 |
| **宿主队列注入** | iOS Engine/Layout 轮转复用 2 条 `.userInitiated` 串行 GCD 队列（每任务独立 `@autoreleasepool`）；Android 共用 1 条显示优先级 `HandlerThread`（常驻 JVM，零反复 JNI attach/detach）。 |

---

## 2. 组件清单

### 2.1 已完整实现的内建组件（15 个）

| 类别 | 组件 | 关键能力 |
|---|---|---|
| **布局容器** | `View`、`Row`、`Column` | Flex 布局（Yoga `main@403c3632`）、背景色、边框/分角圆角、阴影、透明度、裁剪、自动 View Flattening |
| **卡片容器** | `Card` | 带圆角/阴影/内边距语义的卡片容器 |
| **滚动与列表** | `Scroll`、`List` | `Scroll` 纵/横滚动；`List` 支持 `cells` 虚拟化、方向性窗口预载、锚点保持、O(1) `applyListEdit` |
| **展示组件** | `Text`、`Image` | `Text` 支持字号/字重/颜色/对齐/行数/行高/字距与测量缓存；`Image` 支持 `url`/`fit`/`placeholder` 与加载/错误事件 |
| **Structured inline content** | `RichText` | `props.spans` contains ordered text and image runs. Each field accepts a binding. A string `action` on a run identifies the host action. |
| **交互与表单** | `Button`、`CheckBox`、`TextField` | `Button` 点击与禁用态；`CheckBox` 支持 `checked`/`indeterminate`/样式定制；`TextField` 支持 `value`/`placeholder`/`readOnly`/`input` 事件 |
| **Separator** | `Divider` | `props.axis` or `props.orientation` selects horizontal (default) or vertical. Thickness defaults to 1 and color to `#E5E5E5`. Explicit layout dimensions override thickness. |
| **Native controls** | `Switch`, `Slider` | Switch emits `change {checked}`. Slider emits `change {value}` during adjustment and `changeEnd {value}` on completion. Both support disabled state, accessible descriptions, color overrides and action chains. |

The [shared controls example](../examples/shared/controls.json) binds both controls to data.
A Switch uses `onColor`, `offColor` and `thumbColor`. A Slider uses
`activeTrackColor`, `inactiveTrackColor` and `thumbColor`. The slider defaults to
0 in the range 0–100. A positive `step` snaps to increments from `min`.
Without a step, precision follows the platform widget. Disabled controls reject
change events, including a slider's completion event.

### 2.2 自定义平台组件扩展

通过 `registerComponent`（及 `catalog/` codegen）可注册任意业务自定义组件（仓库内置示范 `CatalogBadge`、`CatalogContainer`），共享 Core 布局、通用样式、事件与增量刷新能力。

### 2.3 目录已声明但为占位的组件（7 个）

`Icon`、`Tabs`、`Modal`、`ChoicePicker`、`DateTimeInput`、`Video`、`AudioPlayer`（当前为 `kPlaceholder`，尚未实现原生绘制）。

---

## 3. 事件、事件链与宿主 Action 总线

- **支持事件**：`press`（单击）、`longPress`（长按，按需懒挂载）、`input`、`change`、`changeEnd`、`load`、`error`。`press` 与 `longPress` 均支持 **capture → target → bubble** 冒泡与 `stopPropagation`。
- **触发时实时求值**：事件参数在触发瞬间使用最新 `state`、列表行 `item` / `index` 及 `event`（`type`/`payload`/`target`/`currentTarget`/`phase`）求值。
- **事件链（`actions`）**：
  ```json
  "events": {
    "press": {
      "actions": [
        { "type": "setState", "when": "${!data.loading}", "params": { "loading": true } },
        { "type": "editList", "params": { "field": "rows", "replace": { "key": "${item.key}", "type": "card", "title": "Updated" } } },
        { "type": "openUrl", "params": { "url": "${item.jumpUrl}", "index": "${index}" } }
      ]
    }
  }
  ```
  - 内置 `setState` 与 `editList` 在链内顺次立即生效，后续步骤可直接读到更新后的 `data`；
  - 所有非内置 `type`（如 `openUrl`、`track`、`toast`、或可选的宿主 `script` 插件）按序打包为 `TemplateActionEvent` 在主线程回调给宿主 `onAction` / `registerActionHandler`。

---

## 4. 三端接入速览

### iOS（Swift）

```swift
// 1. 可选：数据到达后无视图后台预取
TemplatePrefetcher.prefetch(key: "feed-1", json: templateJSON, width: 375)

// 2. 创建视图并注册宿主动作处理器
let view = TemplateView(frame: CGRect(x: 0, y: 0, width: 375, height: 600), imageLoader: loader)
view.registerActionHandler("openUrl") { event in
    // event.type, event.paramsJSON, event.targetID, event.eventType
}

// 3. 加载 JSON（命中预取则主线程零等待同步挂载）或 .txb 二进制模板
view.loadTemplate(templateJSON, prefetchKey: "feed-1")
// view.loadBinaryTemplate(txbData, data: dataJSON, prefetchKey: "feed-1")

// 4. 局部数据刷新 / O(1) 单行更新
view.updateData(#"{"loading": false}"#)
view.applyListEdit(#"{"field":"rows","replace":{"key":"k8","type":"card","title":"New"}}"#)
```

### Android（Kotlin）

```kotlin
// 1. 可选：后台预取
TemplatePrefetcher.prefetch(key = "feed-1", json = templateJson, width = 375f)

// 2. 挂载视图与注册 Action 处理器
val view = TemplateView(context, imageLoader = loader)
view.registerActionHandler("openUrl") { event ->
    // event.type, event.paramsJson, event.targetId, event.eventType
}

// 3. 加载 JSON 或 .txb 二进制模板
view.loadTemplate(templateJson, prefetchKey = "feed-1")
// view.loadBinaryTemplate(txbBytes, dataJson, prefetchKey = "feed-1")

// 4. 局部刷新 / O(1) 单行更新
view.updateData("""{"loading": false}""")
view.applyListEdit("""{"field":"rows","replace":{"key":"k8","type":"card","title":"New"}}""")
```

### 离线编译 `.txb`

```bash
cmake --build --preset host --target templatex_compiler
./out/cmake/host/tools/compiler/templatex_compiler input.json output.txb
```

---

## 5. 实测性能基线（iPhone 18 Pro 模拟器 Release）

同模板 240 行 / 1,000 行列表实测中位数（P50 / Max，ms）：

| 场景 | 首屏 `mount` | 跳转 `scroll` | 展开 `expand` | 头插 `insert`（锚点 `0→0`） |
|---|---|---|---|---|
| **240 行（JSON + keyed）** | 2.54 / 2.83 | 0.37 / 2.11 | 2.11 / 2.19 | 1.67 / 1.84 |
| **240 行（`.txb` + 预取命中）** | **1.78 / 2.43** | 0.38 / 2.42 | 2.09 / 2.16 | **1.57 / 2.15** |
| **1,000 行（`.txb` + 预取命中）** | **2.53 / 2.80** | — | **2.09 / 2.09** | **2.79 / 2.86** |
| **4 秒 1,200 pt/s 连续往返滚动** | 241 ticks，0 空白/缺失，帧间隔 P95 = **16.68 ms**、Max = **16.74 ms** | — | — | — |

更多设计细节见 [v2-pipeline-architecture.md](v2-pipeline-architecture.md) 与 [public-api.md](public-api.md)。
