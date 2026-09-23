# Web integration

The default Web demo builds the C++ document runtime without Yoga (`templatex_enable_yoga=false`). WASM still owns JSON decoding, typed property validation, expression evaluation, data binding, actions, and the resolved component tree. React maps that tree to DOM elements; browser CSS Flexbox owns measurement and layout. Vite handles development and production builds. Mobile targets keep Yoga. The older Yoga-backed `runtime.ts` remains for the optional `templatex_enable_yoga=true` build, but the current demo imports `dom_runtime.ts`.

Web and Electron share `examples/web`. The no-Yoga WASM artifact exports only the explicitly allowlisted TemplateX tree and A2UI APIs; it does not link Yoga, Shell, or the generic C ABI. See the [demo guide](../../examples/README.md).

The demo-only `core/a2ui` adapter is also compiled into the WASM artifact. `createEngine()` exposes `applyA2UI(message)` and `a2uiEvent(componentId)`; the latter returns a v0.9.1 client action with context resolved in C++ at click time and a browser-generated timestamp. These APIs are not a general A2UI implementation or a production host authorization boundary.
The engine receives complete messages only. Model token/SSE reception and JSONL framing live in the Web host, not in the WASM API.

The `ImageLoader` interface in `image.ts` is a platform boundary. The browser default assigns the resolved URL to an `<img>` element and returns a cancellation/cleanup function; a host can replace it to add authorization, URL policy, caching or custom resource schemes. React applies `fit` through `object-fit`. WASM never downloads or decodes image bytes.

## Host-defined components

`createEngine()` exposes `registerComponent(manifest)` before `load`. A React host can pair it with `ComponentRegistry<React.ComponentType<{node: FrameNode}>>`; the manifest declares accepted JSON prop types and the renderer consumes only resolved `node.props`. Unknown custom nodes must be reported as integration errors rather than silently skipped. Browser measurement and reflow are native DOM behavior; custom events and a Modal overlay presenter are not implemented yet.
