<p align="center">
  <img src="docs/assets/templatex-logo.png" alt="TemplateX" width="360" />
</p>

<h3 align="center">High-performance cross-platform C++20 dynamic UI engine for iOS, Android, and Web</h3>

<p align="center">
  Declarative TSX (TS 7.0 + Oxc) · JSON &amp; <code>.txb</code> Binary Templates · Typed C++20 TemplateIR · View Flattening · O(1) Virtual Lists · Async Prefetch
</p>

---

**TemplateX** is a lightweight, cross-platform dynamic UI rendering engine built on a shared **C++20 core** with native renderers for **iOS (UIKit)**, **Android (Views/Kotlin)**, and **Web (TypeScript/DOM)**. Cards, feeds, dynamic pages, and A2UI surfaces are application scenarios built on top of one general-purpose runtime.

On iOS and Android, mount templates with `TemplateView` or integrate directly with `TemplateEngine` and `NativeRenderer`. Swift clients import `TemplateX`. Kotlin clients import from `com.templatex.android`.

- **Declarative TSX authoring (`tools/tsx`)**: [tools/tsx/README.md](tools/tsx/README.md)
- **Full V2 capabilities & component reference**: [docs/capabilities.md](docs/capabilities.md)
- **V2 pipeline & `.txb` architecture**: [docs/v2-pipeline-architecture.md](docs/v2-pipeline-architecture.md)
- **Public API reference**: [docs/public-api.md](docs/public-api.md)
- **AI Agent Skill**: [skills/templatex/SKILL.md](skills/templatex/SKILL.md)
- **Development contract & gates**: [CONTRIBUTING.md](CONTRIBUTING.md)

## Demo Preview

<p align="center">
  <img src="docs/assets/demo-music-home.png" width="340" alt="Music Home with a featured forest mix, a mini player, playlist covers, and fresh releases">
</p>
<p align="center">
  The Music Home feed is authored in <a href="examples/shared/music-home.tsx"><code>examples/shared/music-home.tsx</code></a>.
  <a href="tools/tsx">tools/tsx</a> compiles it into <a href="examples/shared/music-home.txb"><code>music-home.txb</code></a>
  for iOS and Android (<code>loadBinaryTemplate</code>) and <a href="examples/shared/music-home.template.json"><code>music-home.template.json</code></a>
  for Web. All three load the same <a href="examples/shared/music-home.data.json">business data</a>.
</p>

## Highlights

- **Declarative TSX, JSON, and `.txb` templates — one typed C++20 `TemplateIR`**: Author templates in native React-style **TSX** checked by **TypeScript 7.0** and statically lowered via **`oxc-parser`** ([tools/tsx](tools/tsx/README.md)), deliver **JSON** dynamically from servers/AI streams, or precompile offline to compact **`TXB1` (`.txb`)** binaries. Both JSON and TXB decode directly into a strongly typed in-memory `TemplateIR` (`DecodedTemplate`), keeping `TemplateAssembler` and `LayoutContext` free of internal RapidJSON trees.
- **Zero-dependency C++ expression engine**: Handwritten recursive-descent parser ([TemplateXExpression.g4](core/expression/TemplateXExpression.g4)) with short-circuiting, optional chaining, compile/eval budgets, and path-level dependency tracking—no ANTLR4 or Java runtime required.
- **Fine-grained partial refresh & O(1) virtual lists**: `DependencyIndex` recomputes only affected bindings, `FlattenedDiff` preserves live native views in place (no image flicker), and `applyListEdit` updates keyed rows in O(1) while preserving scroll anchors and cell identity.
- **C++ View Flattening**: Automatically flattens pure layout containers (`View` / `Row` / `Column`) after Yoga layout with clip-overflow, shadow, scroll-root, and virtual-row guards—cutting 23%–47% of native views and 77%–87% of initial render operations.
- **Zero-copy platform boundaries**:
  - **iOS**: Direct consumption of borrowed C++ `TXAppleOp[]`/`TXAppleValue[]` batches, typed `TXTextMeasureSpec` + zero-copy 512-entry LRU cache, per-component `UIView` recycle pool, and 2 shared `.userInitiated` serial GCD queues with per-work-item autorelease pools.
  - **Android**: Little-endian `DirectByteBuffer` (`RenderParcel`) with cached JNI `jclass`/`jmethodID`, `StaticLayout` LRU cache + custom-drawn text/rich-text views, `View` recycle pool, and a shared display-priority `HandlerThread`.
- **Headless async prefetch**: `TemplatePrefetcher` precomputes parsing, binding, layout, flattening, and initial batches off the main thread (bounded 20-item LRU) for synchronous zero-wait mount on screen.
- **Action chains & host action bus**: Trigger-time expression evaluation for `press`, `longPress` (lazy-mounted), `input`, `change`, `changeEnd`, `load`, and `error`, with ordered `actions` chains (`when` guards, built-in `setState`/`editList`, and main-thread `TemplateActionEvent` callbacks to host handlers).
- **16 built-in components + custom registration**: `View`, `Row`, `Column`, `Card`, `Scroll`, `List`, `Tabs`, `Text`, `RichText` (structured `spans`; iOS backed by [RichTextView](https://github.com/FeliksLv01/RichTextView), Android by `SpannableStringBuilder`/`StaticLayout`), `Image`, `Button`, `CheckBox`, `TextField`, `Divider`, `Switch`, `Slider`, plus dynamic host `registerComponent`.

## Performance Snapshot

Measured on **iPhone 18 Pro Simulator (iOS 27.0, Release)** with a multi-field feed card template (median P50 / Max, ms):

| Workload | Mount | Jump Scroll | Expand Row | Prepend Row (Anchor `0→0 pt`) |
|---|---|---|---|---|
| **240 rows (JSON + keyed)** | 2.54 / 2.83 | 0.37 / 2.11 | 2.11 / 2.19 | 1.67 / 1.84 |
| **240 rows (`.txb` + prefetch)** | **1.78 / 2.43** | 0.38 / 2.42 | 2.09 / 2.16 | **1.57 / 2.15** |
| **1,000 rows (`.txb` + prefetch)** | **2.53 / 2.80** | — | **2.09 / 2.09** | **2.79 / 2.86** |
| **4s 1,200 pt/s continuous scroll** | 241 ticks, 0 incomplete / 0 empty, frame interval **P95 16.68 ms / Max 16.74 ms** | — | — | — |

## Repository Layout

```text
TemplateX/
├── catalog/                Shared TypeScript component & property type contracts
├── cmake/                  CMake compiler options and package configuration
├── core/
│   ├── base/               Status, logging, C++20 utilities (Overloaded, parse_utils), binary I/O, threading
│   ├── binary/             Typed TemplateIR (DecodedTemplate), TXB1 (.txb) compiler/decoder, disk cache
│   ├── binding/            Path-level dependency index
│   ├── catalog/            Component, function, and action capability registry
│   ├── component/          Typed components, consteval-indexed property catalog, generated tables
│   ├── diff/               Ordered platform mutation batches
│   ├── expression/         Modular zero-dependency C++ recursive-descent parser & budgeted evaluator
│   ├── layout/             Layout contract, typed text measurement, and Yoga engine
│   ├── public/             Host-facing C++ API
│   ├── renderer/           Modular TemplateAssembler (IR-backed), slim Element DOM, exception-free LayoutContext, ViewFlattener
│   ├── runtime/            Update transaction orchestration
│   ├── shell/              Actors, host-injected queues, frame commits, headless PrefetchCache
│   ├── state/              Instance state, revisions, and O(1) keyed list edits
│   └── value/              Typed Value model and boundary JSON helpers
├── platform/
│   ├── common/             Stable C ABI (TemplateX*)
│   ├── ios/                Swift/C++ bridge and UIKit library
│   │   └── {api,renderer,components,views,generated}/
│   ├── android/            Kotlin library and JNI bridge
│   │   └── library/src/main/java/com/templatex/android/{api,renderer,components,views,generated}/
│   └── web/                TypeScript template runtime and React/DOM renderer
├── skills/templatex/       AI Agent skill (SKILL.md)
├── third_party/yoga/       Pinned Yoga build configuration (private symbol prefixing)
├── testing/                Host, ASan/UBSan, TSan, and package-consumer tests
├── examples/               Shared fixtures and iOS / Android / Web demos
└── tools/                  Dependency sync, codegen, symbol gates, templatex_compiler CLI, and tsx/ compiler
```

## Setup and Build

### Core C++ & Tests

```bash
python3 tools/sync_deps.py
cmake --preset host
cmake --build --preset host --parallel
ctest --preset host --output-on-failure
python3 tools/check_exported_symbols.py out/cmake/host/lib/libTemplateX.dylib
python3 tools/check_yoga_symbols.py out/cmake/host/lib/libTemplateX.a
```

Native dependency sync pins **Yoga** (`403c3632a198eac10694c6ec6ba6676fb43dcb76`, private `templatex_yoga` / `YG*` symbol prefixing so hosts with their own Yoga copy coexist cleanly) and **RapidJSON** (`24b5e7a8b27f42fa16b96fc70aade9106cf7102f`).

### Offline `.txb` Binary Compiler

```bash
cmake --build --preset host --target templatex_compiler
./out/cmake/host/bin/templatex_compiler examples/shared/card.json /tmp/card.txb
```

### Declarative TSX Compiler (`tools/tsx`)

Author templates in React-style `.tsx` with `import { Column, Props, Text } from 'templatex'`, type-checked by **TypeScript 7.0** and lowered via **`oxc-parser`** to standard JSON or `.txb`:

```bash
npm ci --prefix tools/tsx
npm run generate-types --prefix tools/tsx
node tools/tsx/cli.mjs tools/tsx/examples/card.tsx -o /tmp/card.json --txb /tmp/card.txb
node tools/tsx/test.mjs
```

See [tools/tsx/README.md](tools/tsx/README.md) for authoring rules, supported expression lowering, and examples.

### Platform Demos & Verification

For iOS, Android, and Web build/test instructions, see [examples/README.md](examples/README.md) and the verification gates in [CONTRIBUTING.md](CONTRIBUTING.md).

## Documentation

- [Declarative TSX Compiler](tools/tsx/README.md)
- [V2 Capabilities Manual](docs/capabilities.md)
- [V2 Pipeline & `.txb` Architecture](docs/v2-pipeline-architecture.md)
- [Public API Reference](docs/public-api.md)
- [Template Runtime & Boundaries](docs/template-runtime.md)
- [Theme Configuration](docs/theme-design.md)
- [List Preload & Anchor Design](docs/list-preload-design.md)
- [AI Agent Skill (`SKILL.md`)](skills/templatex/SKILL.md)
