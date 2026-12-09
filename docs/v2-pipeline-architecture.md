# TemplateX V2 全链路渲染架构与 `.txb` 二进制格式设计

本文档定义 TemplateX 的全链路 V2 重构方案，目标是在**保留服务端下发 JSON 的便利性**前提下，彻底消除客户端运行时的“四次拆装箱、全链路字符串、无视图展平、整表拷贝”等结构性损耗，使单卡冷启、局部状态刷新、复杂深树页面、A2UI 流式更新与长列表全部进入统一的高性能快路径。

---

## 1. 现状诊断：V1 链路的 5 个结构性瓶颈

当前 V1 链路中，每个节点都要经历：

```text
JSON 输入
  → RapidJSON + native expression parser 编译
  → ElementData（core/renderer/dom/element.h：每节点固定 35+ 字段、15 个默认 std::string、16 个 optional<Value>）
  → ElementData::Props()/Style() 把强类型字段重新装箱回动态 Value::Object
  → 拆成大量 SetProperty{std::string id, PropertyDomain, std::string name, optional<Value>}
  → 打包为 TXAppleOp[] / TXAppleValue[]（全字符串）
  → Swift NativeBatch 二次拷贝为 String + TemplateJSONValue + [RenderOperation]
  → NativeRenderer 拿 String 查字典、塞 4 个 Set<String>，再解析回强类型属性
  → 1:1 创建所有 UIView（含纯排版的 View/Row/Column）+ 主线程 TextKit 排版绘制
```

核心问题（与是否为 List 无关，所有模板类型都会触发）：

1. **四次拆装箱与字符串往返**：`core/component/property_catalog.h` 已经定义了 `ComponentType` 和 `PropertyId : uint8_t`，但在 `ElementData → Mutation → TXAppleOp → RenderNode` 边界上又被重新退化成了字符串与动态 JSON 值。
2. **模板编译与业务数据强耦合**：每次 `Load` 同时解析模板结构与业务数据，既无法跨实例复用编译结果，也导致大业务数据（如 1,000 行）撞上模板 `BudgetError: string bytes`。
3. **无 View Flattening（视图展平）**：纯布局容器（`View`/`Row`/`Column`）1:1 生成真实平台视图，直接推高 `UIView` 创建数、样式指令数与主线程长尾（模拟机首屏长尾 > 20 ms）。
4. **粗粒度状态更新**：`UpdateData` / `ApplyListEdit` 在数组更新时仍存在 O(N) 扫描、整份 `Value::Array` 深拷贝与整字段 `PatchValues`。
5. **平台层无复用池 & 并发耦合**：Engine Actor 与 Layout Actor 共享队列（`kMostOnEngine`），平台端无按 `ComponentType` 的轻量视图复用池，文本测量无跨实例 LRU 缓存。

---

## 2. V2 目标全链路：双入口、单内核

V2 将“传输/下发格式”与“运行时执行内核”解耦：

```text
【入口 A：离线预编译下发】
JSON/TS DSL ──(templatex-compiler CLI)──▶ .txb 二进制（CDN 下发） ──────┐
                                                                         ├──▶ CompiledTemplate（不可变内存 IR）
【入口 B：服务端/AI 动态下发 JSON】                                       │
服务端 JSON ──(Core Compiler，后台编译 + 按 hash 落盘 .txb 缓存)─────────┘            │
                                                                                      ▼
【业务数据：继续走 JSON / Patch】                                            Runtime Instance
JSON / Delta ──▶ 只读 SharedData + 路径索引 ─────────────────────────────▶  窄 ElementTree（NodeHandle: uint32_t）
                                                                                      │
                                                                                      ▼
                                                                            Yoga Layout（仅脏子树）
                                                                                      │
                                                                                      ▼
                                                                            C++ View Flattener（压平纯布局容器）
                                                                                      │
                                                                                      ▼
                                                                            Flattened Diff（5 种结构指令 + 节点级强类型 Props）
                                                                                      │
                                                                                      ▼
                                                                            零拷贝 RenderBatchView（4-float LayoutMetrics）
                                                                                      │
                                                                                      ▼
                                                                            平台渲染器（组件复用池 + 文本测量 LRU / 可选异步绘制）
```

---

## 3. 自研 `.txb`（TemplateX Binary）格式规范

`.txb` 是 TemplateX 自研的轻量级、零依赖、小端序二进制格式，同时服务于**发布期离线预编译**和**客户端 JSON 首次编译后的本地落盘缓存**。

### 3.1 文件头（Fixed Header，16 字节）

| 偏移 | 长度 | 类型 | 字段 | 说明 |
|---|---:|---|---|---|
| `0x00` | 4 | `char[4]` | `magic` | 固定 `"TXB1"` |
| `0x04` | 2 | `u16` | `format_version` | 格式版本号（当前 `1`） |
| `0x06` | 2 | `u16` | `flags` | bit0: 含调试符号名；bit1: 含字节码表达式 |
| `0x08` | 4 | `u32` | `catalog_hash` | 由 `catalog/generated-type-model.json` 计算的 32 位指纹；客户端校验不匹配时自动回退 JSON 重编 |
| `0x0C` | 4 | `u32` | `total_bytes` | 文件总字节数，用于边界校验 |

### 3.2 段目录（Section Directory）

紧跟 Header：
- `section_count: u8`
- `sections[section_count]`，每项 **9 字节**：`{ tag: u8, offset: u32, length: u32 }`
- 未知 `tag` 可安全跳过，保证向前兼容。

### 3.3 核心段定义

| Tag | 名称 | 内容与零拷贝策略 |
|---:|---|---|
| `1` | `STRINGS` | 去重 UTF-8 字符串常量池：`count: u32` + 偏移表 `offsets[count + 1]: u32` + 连续 UTF-8 字节区。运行时直接以 `std::string_view` 指向 buffer，零拷贝。 |
| `2` | `NODES` | 前序扁平原型节点数组：`node_count: u32` + 定长节点记录 `{ proto_id: u32, parent_idx: u32, component_type: u16, custom_type_str: u32, flags: u16, static_prop_offset: u32, static_prop_count: u16, binding_offset: u32, binding_count: u16, event_offset: u32, event_count: u16 }`。 |
| `3` | `STATIC_PROPS` | 紧凑静态属性数组，**编译期剔除所有默认值**。每项：`{ prop_id: u16, domain: u8, value_tag: u8, payload: u64 }`（`bool/i32/f32/f64/rgba_u32` 直接内联在 `payload`；字符串存 `string_id`；复合值指向常量池偏移）。 |
| `4` | `BINDINGS` | 动态绑定表：`{ prop_id: u16, domain: u8, flags: u8, expr_id: u32 }`。 |
| `5` | `EXPRS` | 预编译表达式表：前期存紧凑 AST 字节流，后续演进为 stack/register 字节码；每条表达式附带静态分析出的 **依赖路径列表（`DataImpactSummary`）**，加载阶段零词法/语法分析。 |
| `6` | `EVENTS` | 事件表：`{ event_name_str: u32, action_str: u32, param_expr_offset: u32, param_expr_count: u16, capture: u8 }`。 |
| `7` | `COMPONENTS` | 模板内自定义子组件（`components` 定义）及 `cells` 入口索引，指向 `NODES` 区间。 |
| `8` | `CUSTOM_SYMBOLS` | 可选。仅在使用业务扩展组件/扩展属性时出现，将 `custom_prop_id` 映射到 `STRINGS`。 |

---

## 4. 核心运行时链路改造设计

### 4.1 模板与数据分离（`CompiledTemplate` + `SharedData`）

- **`CompiledTemplate`**（不可变、可 `std::shared_ptr` 跨实例共享）：
  - 持有 `.txb` buffer（或内存编译产物）及解析后的扁平索引视图；
  - 同一模板实例化 100 张卡片时，只编译/解码 1 次。
- **`SharedData`**（运行时数据层）：
  - 业务 JSON 解析一次进入不可变值树；
  - `DataBudget` 与 `TemplateBudget` 分离：大列表数据不再触发模板级 `BudgetError: string bytes`；
  - 针对 keyed 数组维护 `key -> index` 哈希索引与 COW（写时局部复制）或槽位就地更新，实现 **O(1)** 单项替换/插入/删除。

### 4.2 窄节点模型与整型句柄

替换 [element.h](file:///Users/lvyou4/Desktop/A2UIWorkSpace/TemplateX/core/renderer/dom/element.h) 中的巨无霸 `ElementData`：

```cpp
using NodeHandle = uint32_t;  // 0 表示无效句柄，稠密分配，支持 O(1) 槽位数组索引

struct ElementCore {
  NodeHandle handle = 0;
  NodeHandle parent = 0;
  uint32_t proto_id = 0;          // 指向 CompiledTemplate 原型节点，用于复用与默认值回退
  ComponentType type = ComponentType::kView;
  uint8_t dirty_flags = 0;        // UpdateScope 位掩码
  uint8_t visual_flags = 0;       // has_bg / has_border / has_radius / has_shadow / has_event / has_a11y
  float opacity = 1.0f;
  LayoutStyle layout;             // Yoga 布局样式
  std::vector<NodeHandle> children;
  // 按组件类型按需分配的窄 Payload（TextPayload / ImagePayload / CheckBoxPayload / TextFieldPayload / ListPayload / CustomPayload）
  std::unique_ptr<ComponentPayload> payload;
};
```

- 纯布局容器 `View`/`Row`/`Column` 的 `payload == nullptr`，内存占用降低 70%+，构造零 `std::string` 分配。
- `UpdateResolvedData` 直接按 `PropertyId` 位掩码记录本轮变化字段（`uint64_t dirty_prop_mask[2]`），不再把 C++ 字段反序列化回 `Value::Object`。

### 4.3 细粒度路径依赖与脏子树重算

- 表达式求值时，由 `ExprContext` 记录本次读取的精确路径（例如 `data.title`、`data.rows[k8].detail`），注册到 `DependencyIndex`（映射到 `NodeHandle + binding_idx`）。
- 数据更新时（无论是单字段 patch、A2UI 增量消息还是 keyed 列表单行修改）：
  1. 仅收集受变化路径影响的 `NodeHandle` 集合；
  2. 只重算这些节点的绑定表达式，并按 `PropertyDefinition::scope` 精确标记 `kPaint / kMeasure / kLayout / kStructure`；
  3. 仅当节点标了 `kMeasure / kLayout / kStructure` 时才向上标脏 Yoga 节点并执行局部 relayout。

### 4.4 C++ 侧 View Flattening（视图展平）

在 Layout 完成之后、Diff 之前增加 `ViewFlattener` 阶段：

- **可展平判定条件**（必须同时满足）：
  1. 节点是纯布局容器（`ComponentType::kView / kRow / kColumn` 且非根节点、非虚拟列表行根、非显式禁止展平）；
  2. 无可见视觉修饰：`background_color` 为空、`border` 无效、`border_radius` 无效、`box_shadow` 为空；
  3. 无独立交互/语义：无事件监听、非独立无障碍焦点节点；
  4. **无越界裁剪语义**：若 `overflow == "hidden"`，必须检查所有直接子节点的布局框均位于容器 `[0, width] × [0, height]` 内；一旦存在子节点越界则保留该容器视图，确保裁剪像素 100% 一致。
- **展平透传规则**：
  - 被展平容器不生成 `FlattenedNode`；
  - 将 `(accum_x + node.x, accum_y + node.y)`、`accum_opacity * node.opacity`、`accum_disabled || node.disabled` 向下透传给子节点；
  - 最终产出扁平化视图树 `FlattenedTree`，每个节点携带 `{ NodeHandle, ComponentType, reuse_key, LayoutMetrics(x, y, w, h), effective_opacity, effective_disabled }`。

### 4.5 极简 5 指令 Diff 与零拷贝 `RenderBatchView`

替换当前 [mutation.h](file:///Users/lvyou4/Desktop/A2UIWorkSpace/TemplateX/core/diff/mutation.h) 的 9 种指令（特别是消灭逐属性 `SetProperty` 字符串爆炸）：

- **5 种结构/更新指令**：
  1. `Create(NodeHandle, ComponentType, custom_type_sv, initial_props_slice, LayoutMetrics)`
  2. `Update(NodeHandle, dirty_prop_mask, changed_props_slice, optional<LayoutMetrics>)`
  3. `Insert(parent: NodeHandle, child: NodeHandle, index: u32)`
  4. `Remove(parent: NodeHandle, child: NodeHandle)`
  5. `Move(parent: NodeHandle, child: NodeHandle, to_index: u32)`
  （以及批级 `SetRoot(NodeHandle)` / `SetRootSize(w, h)`）
- **Diff 算法**：在 `FlattenedTree` 的子节点列表上先执行**首尾双指针快速匹配**，中间未匹配段按 `NodeHandle / reuse_key` 查表生成 `Move / Insert / Remove`。
- **零拷贝跨语言边界**：
  - **Apple（Swift/C++ Interop）**：C++ 回调传入只读的 `TXBatchView`（连续 `TXOp[]` + 强类型 `TXPropEntry[]` + `const uint8_t* string_arena`），Swift 渲染器直接按 `NodeHandle` 下标访问数组槽位（`slots[Int(handle)]`），直接 `switch prop.id` 写入 UIKit 视图，**不再构造 `[RenderOperation]` 和 `TemplateJSONValue`**，不再维护 4 个 `Set<String>`。
  - **Android（JNI）**：同一份连续内存直接通过单个 `DirectByteBuffer` 跨 JNI 传递，Kotlin 端一次读取整批。
  - **Web**：TypeScript 侧共享同一套 `ComponentID` / `PropID` 契约，保持三端语义一致。

### 4.6 平台渲染层与并发管线

- **Actor 队列解耦**：将 `Engine Actor`（编译/状态/表达式）与 `Layout Actor`（Yoga + 文本测量）拆为独立串行队列，并允许后台预热/预布局任务在独立低优先级/UserInitiated 队列生产 `FlattenedTree` 供主线程直接消费。
- **组件级 `UIView` 复用池**：平台渲染器按 `ComponentType` 维护有界视图复用池（`Remove/Delete` 时重置脏属性入池，`Create` 时优先出池），非列表场景（如条件渲染、A2UI 局部切换）同样享受零创建收益。
- **文本管线**：
  - 引入线程安全的全局 **CoreText 尺寸测量 LRU 缓存**（`os_unfair_lock` / `pthread_rwlock`，键为 `(text_hash, font_size, weight, line_height, max_lines, max_width_bucket)`）；
  - 为高频长文本卡片预留可选的 `CALayer` 异步绘制事务合批开关，进一步压平主线程光栅化长尾。

---

## 5. 分期实施路线与验收标准

### 5.0 基准测试前置（在 Phase 1 之前补齐）

建立覆盖 4 类真实负载的统一回归与性能基准（同时记录 P50 / P95 / Max、总指令数与实际 `UIView` 数）：
1. **复杂单卡冷启**（多层嵌套容器 + 多文本 + 圆角边框，含首次 JSON 编译与二次 `.txb` 命中两种口径）；
2. **局部状态刷新**（单字段变更、A2UI 增量更新、条件分支显隐切换）；
3. **深层嵌套页**（测试 View Flattening 前后的 `UIView` 缩减率与视觉像素一致性）；
4. **1,000 行异构长列表**（首屏、快滑往返、单行展开变高、头部插入保锚点）。

### 5.1 四个可独立合入的 Phase

| Phase | 改造范围 | 关键交付物 | 验收门槛 |
|---|---|---|---|
| **Phase 1：数据分离与窄节点** | `CompiledTemplate` 与 `SharedData` 拆分；`NodeHandle(uint32_t)`；瘦身 `ElementCore` + `ComponentPayload`；O(1) keyed list 状态更新；拆分模板/数据预算 | 1,000 行列表不再触发 `BudgetError`；单行更新 Core 耗时与总行数解耦（O(1)） | 全量 Core CTest + iOS/Android/Web 既有测试 100% 通过 |
| **Phase 2：`.txb` 编解码与本地缓存** | 实现 `.txb` 编译器、加载器、离线 CLI 与客户端 JSON→`.txb` 落盘缓存（含 `catalog_hash` 自动降级） | 二次加载 0 JSON 解析、0 expression 编译；二进制往返语义 100% 等价 | 新增 `.txb` 往返/损坏/版本不匹配降级单测 |
| **Phase 3：C++ View Flattening + 5 指令 Diff** | 接入 `ViewFlattener` 与 `FlattenedDiff`；消除默认值下发；将碎 `SetProperty` 合并为节点级更新 | 典型复杂卡片 `UIView` 数下降 ≥ 40%，首屏渲染指令数下降 ≥ 65% | 越界裁剪、圆角、阴影、透明度叠加、点击命中、无障碍像素与行为回归全过 |
| **Phase 4：零拷贝边界 + 平台绘制/并发** | Apple `TXBatchView` 零拷贝消费（移除 `TemplateJSONValue` 中转）；组件 `UIView` 复用池；CoreText 全局测量 LRU；Engine/Layout 队列解耦 | 首屏 P50 < 2.0 ms、P95 < 5.0 ms、消除 20 ms+ 单帧长尾，滚动稳帧 | 模拟器 + 真机长尾与连续滚动验证通过 |
