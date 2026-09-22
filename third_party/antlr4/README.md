# ANTLR4

`tools/sync_deps.py` 固定下载 ANTLR 4.13.2：

- `source/`：C++ Runtime，供 TemplateX 生成的 Parser 和 Visitor 链接。
- `tool/antlr-4.13.2-complete.jar`：仅在构建期从 grammar 生成 C++ 源码。

GN 将 Runtime 的 `antlr4` / `antlrcpp` namespace 映射为 `templatex_antlr4` / `templatex_antlrcpp`，避免与宿主中
可能存在的另一份 ANTLR4 C++ Runtime 发生符号冲突。Runtime 内部启用异常和
RTTI，但异常不得跨越 TemplateX 的公开 C ABI。
