<p align="center">
  <img src="docs/assets/templatex-logo.png" alt="TemplateX" width="360" />
</p>

# TemplateX

TemplateX is a cross-platform JSON UI DSL engine. Cards and A2UI surfaces are application scenarios, not core types. It borrows Lynx's modular C++ layering and platform renderer boundary while keeping a narrower scope: structured JSON, constrained expressions, typed component properties, dependency-aware updates, Yoga layout, frame-batched node deltas, and platform bridges.

For repository ownership, component extension, generated-code rules, and the verification gate, read [CONTRIBUTING.md](CONTRIBUTING.md).
For a single-page overview of all V2 capabilities, components, `.txb` binaries, action chains, prefetching, and benchmarks, read [docs/capabilities.md](docs/capabilities.md) (and [skills/templatex/SKILL.md](skills/templatex/SKILL.md) for AI agents).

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
│   ├── expression/         recursive-descent parser, AST, type inference, budgeted evaluation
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
│   └── web/                TypeScript template runtime and DOM renderer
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

Native dependency sync pins Yoga commit `403c3632a198eac10694c6ec6ba6676fb43dcb76` and RapidJSON commit `24b5e7a8b27f42fa16b96fc70aade9106cf7102f`. The C++ expression parser uses the standard library.

The expression library supports compiled, repeatable evaluation, short-circuiting, and dependency-read tracking. `TemplateAssembler` uses it for `props`/`style` bindings and event parameters evaluated on click. See the [expression guide](core/expression/README.md).

Component and property definitions are typed in [`core/component/property_catalog.h`](core/component/property_catalog.h). The component allowlist, ordinary platform component manifests, and covered property applicability are generated from the [TS type declarations](catalog/README.md) and implementation policy in `tools/codegen/runtime_policy.py` into Core and all three platform projections. Platform components such as `CatalogBadge` and `CatalogContainer` use generated typed props and register their native/Web implementation by name; the public template input remains JSON. Core value validation, layout projection, and special component/event semantics remain handwritten. Evaluated layout properties are projected onto Yoga-facing `LayoutStyle`. This follows Lynx's separation of attributes, styles, and layout consumption without importing its full CSS system. See [CONTRIBUTING.md](CONTRIBUTING.md) for the generation and format gates.

Build all default targets:

```bash
cmake --build --preset host --parallel
```

For build, launch, and acceptance instructions for the four platform demos, see the [demo guide](examples/README.md). Web/Electron use the TypeScript runtime, React, Vite, and CSS Flexbox. The former WASM target remains available for size and performance comparisons; building it requires Emscripten:

```bash
python3 tools/build_demo.py web
```

## Established boundaries

- The input model is structured JSON; raw CSS is not accepted.
- iOS and Android use the pinned Yoga layout engine. The default Web/Electron demo evaluates JSON and expressions in TypeScript, emits typed node mutations, and lets browser CSS Flexbox measure and lay out nodes.
- Web/Electron CSS Flexbox is the chosen layout implementation. Shared JSON style semantics are verified with common fixtures; platform measurement and frame differences are recorded rather than treated as a pending Yoga WASM migration.
- Private Yoga `YG*` identifiers and its C++ namespace are prefixed during dependency sync. The dynamic library exports only the `TemplateX*` C ABI, allowing coexistence with a host's Yoga copy.
- Mobile Yoga and browser Flexbox consume the same resolved, typed style subset, but browser default sizing, text measurement, and pixel output may differ; cross-platform parity needs explicit tests.
- The mobile demos include RapidJSON decoding and dependency-aware updates. Web/Electron use TypeScript JSON parsing, expression binding, DOM text measurement and CSS Flexbox. Web data patches evaluate affected bindings and emit changed properties; structural changes rebuild the affected subtrees before diffing. Shell sends typed mobile batches through PaintingContext/Renderer::Apply, while Web accumulates mutations into a microtask and updates per-node stores/DOM hosts. Native layout inputs are prepared only for dirty nodes. Full snapshots are diagnostic exports. Physical-device performance baselines and network actions are outside this migration.

See [global theme configuration](docs/theme-design.md) for host providers, Hi Demo resources, update semantics and font scaling.

For the template/input/instance terminology and runtime boundaries, see [template runtime](docs/template-runtime.md).
