# TemplateX

TemplateX is a cross-platform JSON UI DSL engine. Cards and A2UI surfaces are application scenarios, not core types. It borrows Lynx's modular C++ layering and platform renderer boundary while keeping a narrower scope: structured JSON, constrained expressions, typed component properties, dependency-aware updates, Yoga layout, frame-batched node deltas, and platform bridges.

## Repository layout

```text
TemplateX/
├── cmake/                  CMake compiler options and package configuration
├── core/
│   ├── base/               Status, logging, and threading primitives
│   ├── value/              JSON value model
│   ├── catalog/            Component, function, and action capabilities
│   ├── component/          Typed components, property catalog, and stable IDs
│   ├── state/              Instance state and revisions
│   ├── expression/         ANTLR4 parser, AST, type inference, budgeted evaluation
│   ├── shell/              Actors, UI/engine/layout scheduling, frame commits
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
│   └── web/                Emscripten/WASM document API and DOM renderer
├── third_party/yoga/       Pinned Yoga build configuration
├── testing/                C++ smoke tests
├── examples/               Minimal layout examples and platform demos
└── tools/                  Dependency sync and build entry points
```

## Setup and build

```bash
python3 tools/sync_deps.py
cmake --preset host
cmake --build --preset host --parallel
ctest --preset host
python3 tools/check_exported_symbols.py out/cmake/host/lib/libTemplateX.dylib
python3 tools/check_yoga_symbols.py out/cmake/host/lib/libTemplateX.a
```

The sync script pins Yoga 3.2.1, RapidJSON commit `24b5e7a8b27f42fa16b96fc70aade9106cf7102f`, and ANTLR4 4.13.2. ANTLR4 installs both the build-time parser generator JAR and the C++ runtime. The packaging flow applies the [minimal runtime patch](third_party/antlr4/README.md) to exclude ANTLR tree-pattern/XPath APIs unused by TemplateX on all targets. Generating the parser requires Java 17; the final TemplateX artifact does not require a Java runtime.

The expression library supports compiled, repeatable evaluation, short-circuiting, and dependency-read tracking. `TemplateDocument` uses it for `props`/`style` bindings and event parameters evaluated on click. See the [expression guide](core/expression/README.md).

Component and property definitions are typed in [`core/component/property_catalog.h`](core/component/property_catalog.h). Each property declares its domain, value type, applicable components, and update scope; evaluated layout properties are projected onto Yoga-facing `LayoutStyle`. This follows Lynx's separation of attributes, styles, and layout consumption without importing its full CSS system. The current catalog is intentionally small and extensible, not a claim of Lynx property coverage.

Build all default targets:

```bash
cmake --build --preset host --parallel
```

For build, launch, and acceptance instructions for the four platform demos, see the [demo guide](examples/README.md). Web/Electron use React, Vite, and TypeScript. To build the actual WASM artifact, activate the Emscripten SDK first:

```bash
python3 tools/build_demo.py web
```

## Established boundaries

- The input model is structured JSON; raw CSS is not accepted.
- iOS and Android use the pinned Yoga layout engine. The default Web/Electron build sets `TEMPLATEX_ENABLE_YOGA=OFF`: WASM evaluates the JSON document and emits typed node mutations, while browser CSS Flexbox measures and lays it out.
- Private Yoga `YG*` identifiers and its C++ namespace are prefixed during dependency sync. The dynamic library exports only the `TemplateX*` C ABI, allowing coexistence with a host's Yoga copy.
- Mobile Yoga and browser Flexbox consume the same resolved, typed style subset, but browser default sizing, text measurement, and pixel output may differ; cross-platform parity needs explicit tests.
- The demos include RapidJSON decoding, expression-bound properties, click-time event evaluation, list expansion, and dependency-aware updates. Mobile uses platform text measurement and persistent Yoga; Web/Electron use DOM text measurement and CSS Flexbox. Shell sends typed batches through PaintingContext/Renderer::Apply, while Web accumulates mutations into a microtask and updates per-node stores/DOM hosts. Native layout inputs are prepared only for dirty nodes. Full snapshots are diagnostic exports; no snapshot diff drives production rendering. Physical-device performance baselines and network actions are outside this migration.
