# Web integration

This directory builds the WASM artifact containing the C++ Card runtime and Yoga. Demo JSON decoding, data binding, actions, and layout all run in WASM; React and TypeScript consume the resulting frames and render them, while Vite handles development and production builds.

Web and Electron share `examples/web`. The WASM module exports only the explicitly allowlisted TemplateX C ABI, not the private Yoga API. See the [demo guide](../../examples/README.md).
