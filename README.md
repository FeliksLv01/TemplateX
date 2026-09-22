# TemplateX

TemplateX is a cross-platform dynamic UI core for cards and A2UI. It borrows Lynx's modular C++ layering and platform renderer boundary while keeping a narrower scope: structured JSON, surface state, constrained expressions, binding dependencies, Yoga layout, incremental commits, and platform bridges.

## Repository layout

```text
TemplateX/
├── build/                  GN configuration and host/WASM toolchains
├── core/
│   ├── base/               Status, revisions, and basic types
│   ├── value/              JSON value model
│   ├── catalog/            Component, function, and action capabilities
│   ├── component/          Component graph with stable IDs
│   ├── state/              Instance state and revisions
│   ├── expression/         ANTLR4 parser, AST, type inference, budgeted evaluation
│   ├── shell/              Actors, UI/engine/layout scheduling, snapshot commits
│   ├── binding/            Dependency index
│   ├── surface/            Surface lifecycle
│   ├── layout/             Layout contract and Yoga implementation
│   ├── diff/               Platform mutation batches
│   ├── runtime/            Update transaction orchestration
│   └── public/             Host-facing C++ API
├── platform/
│   ├── common/             Stable C ABI
│   ├── apple/              Swift/C++ interop module and small facade
│   ├── android/            Kotlin library, JNI, and main-thread Handler
│   └── web/                Emscripten/WASM Shell and DOM measurement
├── third_party/yoga/       Pinned Yoga build configuration
├── testing/                C++ smoke tests
├── examples/               Minimal layout examples and platform demos
└── tools/                  Dependency sync and build entry points
```

## Setup and build

```bash
python3 tools/sync_deps.py
gn gen out/Default
ninja -C out/Default layout_smoke_test
out/Default/layout_smoke_test
python3 tools/check_exported_symbols.py out/Default/libTemplateX.dylib
python3 tools/check_yoga_symbols.py out/Default/obj/platform/common/libTemplateX.a
```

The sync script pins Yoga 3.2.1, RapidJSON commit `24b5e7a8b27f42fa16b96fc70aade9106cf7102f`, and ANTLR4 4.13.2. ANTLR4 installs both the build-time parser generator JAR and the C++ runtime. Generating the parser requires Java 17; the final TemplateX artifact does not require a Java runtime.

The expression library supports compiled, repeatable evaluation, short-circuiting, and dependency-read tracking. Card uses it for `props`/`style` bindings and event parameters evaluated on click. See the [expression guide](core/expression/README.md).

Build all default targets:

```bash
ninja -C out/Default
```

For build, launch, and acceptance instructions for the four platform demos, see the [demo guide](examples/README.md). Web/Electron use React, Vite, and TypeScript. To build the actual WASM artifact, activate the Emscripten SDK first:

```bash
python3 tools/build_demo.py web
```

## Established boundaries

- The input model is structured JSON; raw CSS is not accepted.
- All four platforms use the same pinned Yoga version. Web/Electron use Yoga in WASM; DOM/CSS only paint the resulting frames.
- Private Yoga `YG*` identifiers and its C++ namespace are prefixed during dependency sync. The dynamic library exports only the `TemplateX*` C ABI, allowing coexistence with a host's Yoga copy.
- Native and WASM share layout rules, but pixel-identical platform typography is not guaranteed.
- The demos include RapidJSON decoding, expression-bound properties, click-time event evaluation, list expansion, native text measurement, Yoga layout, and asynchronous Shell commits on all four platforms. Mobile engine/layout work shares a background queue; Web/Electron use the main event loop. Production-grade incremental updates, VSync batching, reliable per-request acknowledgements, and network actions remain open work.
