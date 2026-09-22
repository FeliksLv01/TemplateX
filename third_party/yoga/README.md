# Yoga

`tools/sync_deps.py` 固定下载并校验 Yoga 3.2.1。同步过程还会生成
`templatex_yoga_prefix.h`：所有 `YG*` 标识符会增加 `TemplateX` 前缀，
`facebook::yoga` 中的 `yoga` 命名空间也会改名，并把 Yoga 自身导出属性收为
hidden。GN 通过 `-include` 将这一个 define 文件注入私有 Yoga 编译单元，原始
Yoga 源码不做修改，从而避免与宿主已有 Yoga 的静态符号冲突。

TemplateX 对外头文件不得直接暴露 Yoga 类型；只有布局适配器可以包含
`templatex_yoga.h`。

TemplateX 固定使用 Yoga 3.2.1。源码不提交到当前工作区，由以下命令下载并校验 SHA-256：

```bash
python3 tools/sync_deps.py
```

`source/` 是生成目录，不应手工修改。升级版本时必须同时更新同步脚本、布局共同用例和四端构建配置。
