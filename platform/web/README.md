# Web integration

The Web demo builds the C++ document runtime without Yoga (`TEMPLATEX_ENABLE_YOGA=OFF`). WASM owns JSON decoding, typed property validation, expression evaluation, data binding, actions, and persistent Elements. It drains typed mutations through the shared platform batch encoder. Browser CSS Flexbox owns measurement and layout; no Yoga frames cross this boundary. Vite handles development and production builds. Mobile targets keep Yoga. The older Yoga-backed `runtime.ts` is retained as historical source only; CMake and the current demo use `dom_runtime.ts`.

## Host logging

After `createEngine`, call `engine.setLogCallback((level, message) => ...)` to
forward warning/error messages to the integrator's own logger. Pass null to
disable. No callback means no output; the SDK does not write to console, retain
log records or upload them. Registration returns false on native failure and
leaves the old callback intact. Normal operation errors still reach `onError`.

Each engine currently creates its own WASM module, so its Core-wide sink is
isolated from other engines. Messages are decoded using the explicit UTF-8 byte
length (not a NUL terminator) into owned JavaScript strings. Calls are synchronous
on the current JS thread. Callbacks must be prompt and synchronous; synchronous
throws are contained at the JS/WASM boundary, not reported recursively. Async
callback rejections are the host's responsibility.

A callback may replace or unregister itself. Other operations on that same
engine, including dispose, are rejected during the callback to avoid reentering
or freeing a document while native evaluation is still active. Schedule such
work after returning if needed. Ordinary dispose clears the callback and native
sink, and later registration is rejected. No function-table allocation, extra
logging queue or runtime identifier is introduced. The historical runtime.ts and
standalone expression WASM export are not wired to this registration wrapper.

## Incremental rendering

`createEngine(onCommit, onError)` exposes a `store`. Each successful operation
drains its owning mutation array immediately; one microtask applies all queued
operations in order. This preserves delete/recreate identity even when several
updates happen before React commits. An invalid input reports an operation error
without publishing changes. A batch decoding/store/consumer failure closes the
engine instead of continuing dependent deltas. There is no revision/ACK or replay
protocol. `dispose()` rejects later operations and cancels queued callbacks; the
host must also unmount its renderer to release DOM/image resources.

`NodeStore` validates a candidate before publication and notifies subscriptions
on touched nodes. Property removal is distinct from a JSON null. It copies the
node index for validation, not a serialized tree. Structural batches additionally
validate the final hierarchy; this is not a claim of O(delta) total CPU work.

`DOMRenderer` owns stable DOM hosts and paints React contents through flat keyed
portals. Parent changes move the same host, instead of reparenting a recursive
React component tree. Explicit deletion releases the host; recreation with the
same ID has a new StoredNode/DOM identity. Text and custom props subscribe per
node. Image effects survive moves, and stale button closures check node identity
before reading the current event handle. Pass `onError` to close the engine when
a React render/custom component fails; the error boundary tears down the UI.

The production Demo never calls full-tree rendering. `engine.debugSnapshot()`
explicitly exports the reference tree for diagnostics and regression comparisons.
The A2UI adapter still constructs a document at the *input* boundary, after which
DSL and A2UI use the same Element/mutation/store/DOM path.

Web and Electron share `examples/web`. The no-Yoga WASM artifact exports only the explicitly allowlisted TemplateX tree and A2UI APIs; it does not link Yoga, Shell, or the generic C ABI. See the [demo guide](../../examples/README.md).

The demo-only `core/a2ui` adapter is also compiled into the WASM artifact. `createEngine()` exposes `applyA2UI(message)` and `a2uiEvent(componentId)`; the latter returns a v0.9.1 client action with context resolved in C++ at click time and a browser-generated timestamp. These APIs are not a general A2UI implementation or a production host authorization boundary.
The engine receives complete messages only. Model token/SSE reception and JSONL framing live in the Web host, not in the WASM API.

The `ImageLoader` interface in `image.ts` is a platform boundary. The browser default assigns the resolved URL to an `<img>` element and returns a cancellation/cleanup function; a host can replace it to add authorization, URL policy, caching or custom resource schemes. React applies `fit` through `object-fit`. WASM never downloads or decodes image bytes.

## Host-defined components

`createEngine()` exposes `registerComponent(manifest)` before `load`. A React host can pair it with `ComponentRegistry<React.ComponentType<{node: FrameNode}>>`; the manifest declares accepted JSON prop types and the renderer consumes only resolved `node.props`. Unknown custom nodes must be reported as integration errors rather than silently skipped. Browser measurement and reflow are native DOM behavior; custom events and a Modal overlay presenter are not implemented yet.
