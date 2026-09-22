# ANTLR4

`tools/sync_deps.py` downloads and pins ANTLR 4.13.2:

- `source/`: the C++ runtime linked by TemplateX's generated parser and visitor.
- `tool/antlr-4.13.2-complete.jar`: generates C++ sources from the grammar at build time only.

GN maps the runtime's `antlr4` and `antlrcpp` namespaces to `templatex_antlr4` and `templatex_antlrcpp` to avoid symbol collisions with another ANTLR4 C++ runtime in the host. Exceptions and RTTI are enabled within the runtime, but exceptions must not cross TemplateX's public C ABI.
