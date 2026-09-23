# ANTLR4 runtime patch

TemplateX pins ANTLR4 4.13.2. `minimal-runtime.patch` removes the upstream `Parser::compileParseTreePattern` methods, which are unused by TemplateX expressions but pull in ANTLR's tree-pattern and XPath implementation. `CMakeLists.txt` excludes those implementation files for every target, including iOS, Android, and WASM. The generated expression lexer/parser and the runtime APIs it uses remain unchanged.

`tools/sync_deps.py` applies the patch after a fresh dependency download and upgrades an existing unpatched 4.13.2 checkout. CMake rejects an unpatched runtime at configure time and directs the developer to run dependency sync. Application is idempotent; an unexpected upstream/source state fails instead of guessing. The synced `source/` directory is ignored by Git. Edit the patch and the build exclusion list, not that generated directory, when updating the dependency.

This is an intentionally limited ANTLR4 runtime, not a drop-in replacement for clients using parse-tree pattern matching or XPath. After changing the patch, run the host expression tests and rebuild/test iOS, Android, and Web/Electron.
