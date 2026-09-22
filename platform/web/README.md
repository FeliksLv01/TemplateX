# Web / Electron

本目录构建 C++ Card Runtime + Yoga 的 WASM 产物。Demo 的 JSON 解码、数据绑定、Action 与布局均在 WASM 内执行；React + TypeScript 只消费 frame 和渲染结果，Vite 负责开发与生产构建。

Web 与 Electron 共用 `examples/web`。WASM 只导出显式白名单中的 TemplateX C ABI，不导出私有 Yoga API。使用说明见 `examples/README.md`。
