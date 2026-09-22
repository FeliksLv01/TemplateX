# Expression

独立 C++ 表达式库，不依赖 Card、Yoga、Renderer 或平台对象。ANTLR4 4.13.2 只负责词法和语法解析；TemplateX 负责 AST、类型检查、值语义、依赖读取和执行预算。

## 编译与使用

在 TemplateX 根目录执行（需要 Java 17，仅构建期使用）：

```sh
python3 tools/sync_deps.py
gn gen out/Default
ninja -C out/Default expression_static expression_test
out/Default/expression_test
```

`JAVA_HOME` 可指定 Java 安装目录。静态库输出为 `out/Default/obj/core/expression/libTemplateXExpression.a`。GN 项目直接依赖 `//core/expression` 即可；`expression_static` 提供包含 ANTLR Runtime 的独立完整归档。

```cpp
std::shared_ptr<const templatex::CompiledExpression> expression;
auto status = templatex::CompiledExpression::Compile(
    "server.price * form.quantity", &expression);
if (!status.ok()) { /* 展示编译错误 */ }
else {
  templatex::ExpressionResult result;
  status = expression->Evaluate(context, &result);
  if (status.ok()) { /* 消费 result.value 和 result.reads */ }
}
```

`context` 是 `Value::Object`，由调用方显式提供 server / form / host / item 等作用域。没有隐式全局变量。AST 脱离 ANTLR parse tree，可反复对新状态求值；库不缓存实例结果。

## 已实现语义

- 算术、数值比较、结构相等、一元运算、严格 bool 逻辑短路、三元、`??`。
- JSON 类型值、Unicode 字符串、数组/对象字面量、成员和动态下标；对象只访问自有键。
- Missing 与 null 区分：缺字段/数组越界产生内部 Missing，`??` 可回退；最终返回 Missing 或普通运算读取 Missing 均报错。普通成员访问的接收者为 Missing/null 时仍报错；可选访问规则见下节。
- 不做隐式类型转换；`+` 只做数字加法，字符串拼接用 `concat`。数字限有限 binary64，整数绝对值不得超过 2^53−1；包括运算结果。
- 内建纯函数白名单：`len`、`concat`、`min`、`max`、`abs`。`len` 按 Unicode 标量计数，不按字节或可见字素计数。函数名和参数数量在编译期检查。
- 基于字面量/运算/函数签名的静态类型推断，不可达分支中可证明的类型错误也拒绝；数据路径类型未知时延迟到求值检查，不提前执行除零等运行错误。
- 语法、Unicode、类型、缺值、算术、预算等错误通过 Status 返回；消息含错误类别和位置。ANTLR / evaluator 内部异常在公共方法边界捕获，不抛给宿主。调用方负责补充节点/属性定位。

## 依赖和预算

### 可选链

支持 `value?.field` 和 `value?.[index]`，不支持 `fn?.()` 或对象方法调用：

```js
form.user?.name ?? '未填写'
server.items?.[form.selected]?.title ?? '暂无'
```

接收者为 null/Missing 时，本次可选访问和同一连续链的剩余访问短路为 Missing，不求值下标、不读取后续字段。只有接收者为空才短路；若接收者存在而属性缺失，后面的普通访问仍报错，需要再次写 `?.`。

```js
null?.user.name ?? 'none'       // 'none'：连续链短路
(null?.user).name              // MissingError：括号截断链
({'user': null})?.user.name    // TypeError：对象存在，user 为 null，后续是普通访问
({'user': null})?.user?.name ?? 'none' // 'none'
```

AST 使用独立 Chain 边界，不让短路标记穿过括号、条件或函数参数。接收者恢复后，会重新读取下标和后续字段并替换依赖集合。编译期仍检查整个表达式中可证明的类型错误和非法函数；可选链不掩盖这些错误。

这不是完整 JS：Missing 不序列化为 undefined，单独输出 `missing?.field` 仍报 MissingError，需通过 `??` 明确兜底；数字/bool/string 的属性访问不做 JS 装箱。`0`、`false`、空串不作为空接收者。

### 读取与限制

`reads` 为当前求值实际读取的 JSON Pointer 集合，包含读取路径的祖先。短路不会订阅未执行分支，动态下标同时记录下标表达式、容器和具体项；失败时保留已读取依赖，便于数据补齐后恢复。每次求值重新生成集合，不沿用上次分支。祖先订阅是保守实现，可能产生额外刷新，尚非最小依赖图。

默认限制：源码 8192 字节、512 tokens（含 EOF）、512 AST 节点、深度 64、10000 执行步骤、10000 累计值节点和 65536 累计字符串字节。值预算覆盖输入校验和中间结果，而不只最终输出；结构比较也计步骤。编译前有源码/token/括号嵌套检查，AST 后再检查左结合链深度。编译上限只允许收紧，其他预算可由可信宿主设置。

## WASM 验证

激活 Emscripten SDK 后运行同一份 C++ 测试：

```sh
gn gen out/expression-wasm --args='target_os="wasm" target_cpu="wasm32" templatex_enable_examples=false'
ninja -C out/expression-wasm expression_test
node out/expression-wasm/expression_test.js
```

表达式和 ANTLR 模块单独启用异常/RTTI，不改变其他 Core 模块的默认设置；WASM 最终链接需要 `-fexceptions`，测试使用 4 MiB 栈。不能将未经测量的包体或性能写成生产结论。

## 仍未实现

Schema 驱动的完整静态类型检查、用户纯函数注册、编译缓存及版本键、静态依赖分析、业务派生值环检测、结构化错误对象，以及 Card 绑定/平台 ABI 接入。本轮没有替换 Demo 的路径绑定，也没有修改现有六个 C ABI 导出。

运行 grammar 为本目录 `HiExpression.g4`，初始来源是工作区 `docs/contracts/HiExpression.g4` 的快照。GN action 将生成物写入 out 下，源码仓库不提交生成器输出；后续语言变更需同步设计附录与测试，不维护两套 evaluator。
