# Web and Electron runtime

To export a standalone package for an independent demo, run `node tools/build_web_runtime.mjs <output-directory>` from the repository root after installing both Web dependency sets. The export contains bundled JavaScript (React remains a peer dependency), declarations, CSS, shared JSON examples and the source revision. Runtime implementation and build tooling stay in this repository.

## Application entry

`index.ts` is the source/package entry. `TemplateView` is the React application component. It owns an internal `TemplateRender`, which assembles the existing template engine, component registry, NodeStore and `DOMRenderer` without host batch wiring.

```tsx
import { createRef } from 'react';
import { TemplateView, type TemplateViewHandle } from '@templatex/web-runtime';
import '@templatex/web-runtime/style.css';

const view = createRef<TemplateViewHandle>();
<TemplateView ref={view} template={templateInput} style={{ width: 320 }}
  onRendered={({ nodeCount }) => console.log(nodeCount)}
  onError={(message) => showError(message)} />;
// After mounting:
view.current?.updateData({ title: 'Updated' });
view.current?.loadTemplate(nextInput);
```

A changed `template` prop loads a new template; ordinary React rerenders and CSS width changes retain engine state and DOM identity. Treat template props as immutable. `onReady` can register custom renderers before the declarative template loads, via the view's `registerComponent` / `registerCatalogComponent`. A supplied `ComponentRegistry` is forked into each view instance, replaying manifests while isolating instance-owned registration. Changing the registry prop replaces the instance. `onRendered` reports an applied mutation commit; browser layout and image loading can complete later.

Unmount closes the owned engine, unsubscribes theme observation and cancels queued commits; StrictMode's discarded instance cannot update its replacement. Explicit `close()` is terminal and removes rendering. A closed imperative handle ignores load/data calls and rejects registration. Rendering or host commit/action callback failures close the instance and reach `onError`. A rejected input retains the prior template and remains recoverable. CSS owns width and text reflow; Web does not add mobile width thresholds, pixel-to-dp conversion or Yoga resize work.

The low-level exports are `TemplateEngine`, `DOMRenderer` and `ComponentRegistry`. `A2UIAdapter` is the existing protocol-to-template converter, not a separately scheduled rendering engine; its supported v0.9.1 subset and action semantics are unchanged. The low-level engine and view retain `applyA2UI` / `a2uiEvent` for specialized hosts; message framing, application and delivery remain host policy. `TemplateRender` is internal and absent from package exports.

Naming: Web exports use ES module scope rather than a native `TX` prefix. Replace the former `TXView`, `TXTemplateEngine`, `TXDOMRenderer`, `TXComponentRegistry` and `TXA2UIAdapter` with `TemplateView`, `TemplateEngine`, `DOMRenderer`, `ComponentRegistry` and `A2UIAdapter`. The former `TemplateXConfiguration` becomes `Configuration`; diagnostic types `FrameNode`, `Snapshot` and `Json` become `RenderNode`, `RenderSnapshot` and `JSONValue`. Previous aliases are removed. Files follow snake case: `template_view.tsx`, `template_engine.ts`, `dom_renderer.tsx`, `component_registry.ts`, `a2ui_adapter.ts`, `configuration.ts`, `image_loader.ts` and `node_store.ts`. Applications and the Demo import the same `platform/web/index.ts` entry.

The package exporter includes JavaScript, declarations and CSS. Verify the result outside the source workspace with `node tools/test_web_package.mjs <exported-package-directory>`: the check copies only the exported package and peer/type dependencies into a temporary consumer, typechecks without source aliases or skipped library checks, builds a production bundle and runs actual rendering, click, update and closure in Chrome.

## Validation (2026-10-27)

- Production build, generated-contract checks and Prettier checks passed. Vite retains its existing large-chunk warning; this change does not claim bundle-size optimization.
- Complete Chrome regression passed: 22 TemplateView lifecycle assertions, 42 typed-renderer assertions, expression/dependency checks, DSL/A2UI transitions, typed/virtual/rich/horizontal Lists, Scroll, images, events, appearance, global theme, display and dedicated TextField/CheckBox suites.
- TemplateView coverage includes StrictMode cancellation, DOM identity, batched patches, default event dispatch, CSS resize, rejected-input recovery, terminal close/unmount, registry replay, host callback failures and invalid registration at construction.
- Electron 38.1.2 production Demo passed DSL/A2UI creation, event context, data updates, reset and mode switching.
- An exported package copied into a temporary external consumer passed TypeScript checking with library checks enabled, export-boundary checks, production bundling and actual Chrome rendering/click/update/close under StrictMode. No TemplateX source aliases are used.

React peer compatibility outside the tested React 19.1.1 dependency set, SSR and other browsers were not exercised. Existing CSS-versus-native measurement differences remain unchanged.

## Runtime responsibilities

Web and Electron use a TypeScript template runtime and browser CSS Flexbox. `template_assembler.ts` validates the JSON template input, evaluates bindings, keeps event handles and emits node mutations. `node_store.ts` applies batches and projects properties through `generated_node_properties.ts`; `dom_renderer.tsx` consumes typed properties and keeps DOM hosts stable. `a2ui_adapter.ts` adapts the supported v0.9.1 Basic Catalog slice to the same JSON template path. The default Web bundle does not load WASM or Yoga. Mobile continues to use the C++ Core and native Yoga.

The expression grammar is shared with C++ at `core/expression/TemplateXExpression.g4`. Run `python3 tools/generate_expression_ts.py` from the repository root after changing it. The generated lexer and parser in `generated_expression/` use ANTLR 4.13.2 and the pinned Web Prettier; install `examples/web` dependencies before regenerating. `--check` and the format gate run before the Web build and test. Built-in component props applicability, primitive types and typed projections come from `catalog/components/*.ts` and `catalog/shared/*.ts`; Web imports these types directly. ts-gyb generates Swift/Kotlin types, and `tools/generate_component_properties.py` combines them with implementation policy for runtime adapters and Core applicability. `Image.src`/`mode` and `List.items` remain compatibility or engine fields; `List.items` has an input-only type and is intentionally excluded from native render properties.

From the root, run `npm ci --prefix tools/codegen`, `npm ci --prefix platform/web`, then `npm ci --prefix examples/web`. Full component generation/check also uses Xcode swift-format. The demo runs with `npm run web` in `examples/web`; `npm test`, `node test.mjs --electron`, and `npm run build` verify the browser and Electron paths. Java 17 and the pinned ANTLR tool from `tools/sync_deps.py --web-parser` are needed for the generation check.

`new TemplateEngine(onCommit, onError)` batches mutations in one microtask. The host can set a synchronous log callback; operations attempted inside it are rejected. `close()` cancels queued delivery. `debugSnapshot()` is for diagnostics; the production renderer reads `NodeStore`. `ImageLoader` stays a browser resource boundary. The A2UI adapter accepts complete messages; JSONL/SSE framing remains in the host.

This migration preserves the demonstrated UI behavior, not full Core equivalence. The TypeScript runtime records expression reads as JSON Pointer dependencies. Ordinary data patches evaluate only matching bindings and emit property mutations only for changed results; list, composite and interaction structure changes rebuild their affected subtrees while retaining unrelated nodes. Structural updates still compare the resulting tree to produce mutations. Runtime validation covers the supported demo slice and is narrower than Core validation. CSS text measurement, rounding and frames can differ from mobile Yoga. Keep shared fixtures and cross-platform behavior tests when extending semantics. The Web A2UI adapter is a demo slice, not complete Basic Catalog conformance or a production authorization boundary.
