# TemplateX integration demos

## A2UI message demo (Web and Electron)

The page now has an **A2UI demo** switch. It feeds the shared [`a2ui-demo.json`](shared/a2ui-demo.json) sequence into a small C++ v0.9.1 Basic Catalog adapter compiled to WASM. `createSurface` creates one surface, `updateDataModel` supplies its data, and `updateComponents` supplies a flat component graph. The adapter resolves the demonstrated absolute data paths and turns `Column`, `Text`, and `Button` into a TemplateX document; the shared typed mutation pipeline updates persistent DOM nodes, with browser Flexbox layout.

Pressing **Update tasks** resolves the Button event context against the current data and produces a v0.9.1 client action envelope (the browser supplies the ISO timestamp). The page then simulates an Agent response with four `updateDataModel` messages. No server, STREAM transport, or RPC is involved. Repeated clicks show that event parameters are evaluated at click time. The existing DSL sample remains available via the **DSL demo** switch.

This adapter is intentionally a demonstration slice, not complete Basic Catalog conformance. It supports one surface, static and data-generated children, relative item paths, and a limited set of rendered components. Complete A2UI messages enter C++; JSONL/SSE framing remains in the host (`src/a2ui-jsonl.ts`). When the generated template is unchanged, Web/Electron call `updateData` instead of reloading it. Unsupported inputs, functions, themes, multi-surface routing, streaming recovery, host authorization, and service integration remain outside this slice. iOS now has `A2UIDocumentEngine` as a reusable message-to-renderer entry point; the standalone iOS screen has not switched to A2UI.

The same `shared/card.json` flows through C++/RapidJSON and data binding on all platforms. Android uses Kotlin, JNI, native Views, and Yoga; iOS uses Swift, UIKit, direct Swift/C++ interoperability, and Yoga. Web/Electron use WASM for expressions/document semantics and React/DOM/CSS Flexbox for layout, without Yoga or absolute frame positioning.

## Interactions

Initially the card shows a three-item list, text, two buttons, and two instances of the same `InfoPair` composition. `template.components.InfoPair` combines a Row with two Text nodes; the use sites pass separate typed `label` and `value` props from root data. The visible “组合组件 · 点击” value changes after “Modify text,” while “组合组件 · 列表” changes after “Refresh list.” This demonstrates reuse and per-instance binding without a native component factory. “Refresh list” also removes an old item, moves a retained-key item, inserts a new item, and updates the title and content height. “Reset” restores the initial JSON. Refresh is a local `set` action; it does not call a server.

Expressions are in the shared JSON, not hard-coded platform logic: the headline uses `??`, the list reads `data.items`/`item`, and the root gap uses `len(data.items) > 2 ? 12 : 8`. Repeatedly pressing the title-update button increments a counter through `${(data.clicks ?? 0) + 1}`. The status parameter reads the old counter in the same click; a ternary expression produces alternating odd/even messages.

Android also shows an expression-inspection panel under the card. It displays the template source and current headline/status returned by C++. Refresh replaces status too, so the text after refresh is not the previous edit-action result. The panel displays values but does not evaluate expressions. The other platforms share the template but do not yet have this panel.

## Prerequisites

Run the commands below from the TemplateX root unless a `cd` is shown. The scripts require Python 3, CMake 3.24+, Ninja, Clang and Java 17+. See the [build guide](../cmake/README.md) for SDK discovery, sanitizer and editor configuration.

```sh
python3 tools/sync_deps.py
```

The sync script pins and verifies dependency archive hashes. Mobile core and WASM share document/expression sources; the default Web target excludes Yoga and mobile Shell dependencies.

## Web / Electron

Requires Node.js 22.12+, npm, and an Emscripten SDK (6.0.10 was verified locally).

```sh
python3 tools/build_demo.py web
cd examples/web
npm ci
npm run web          # http://127.0.0.1:4173
# In another terminal, from examples/web:
npm run electron:dev # Starts Vite and Electron with React hot reload; do not occupy port 4173 twice.
```

Production build and desktop launch:

```sh
npm run build       # Produces dist; build WASM first.
npm run electron    # Builds and loads dist in Electron.
```

Electron disables Node integration and enables context isolation and sandboxing. Pages cannot open arbitrary new windows or navigate freely. Web and Electron share one React page, sample, WASM module, and test suite; there are not two renderer implementations. Development and production runners are available, but no signed installer is built yet.

UI regression tests require Vite to be running for Web and use locally installed Google Chrome:

```sh
npm test
node test.mjs --electron
```

Tests cover the initial three items, both reusable-composition instances and their updates, text editing, refresh to two items, height changes, reset, and width changes. Screenshots are written to `out/evidence`.

## iOS

Requires Xcode 15+ with Swift/C++ interoperability, XcodeGen, xcbeautify, and a JDK for expression generation. The default build targets an arm64 simulator. `App.swift` implements UIKit; `platform/apple/swift/AsyncDocumentEngine.swift` commits Shell updates on display frames. The synchronous DocumentEngine remains for direct Swift/C++ calls and unit tests. Apple's integration uses a Clang module, a small C++ facade, and asynchronous C callbacks—no Objective-C++ screen implementation.

```sh
python3 tools/build_demo.py ios
cd examples/ios
xcodegen generate
set -o pipefail
xcodebuild -project TemplateXDemo.xcodeproj -scheme TemplateXDemo -sdk iphonesimulator -configuration Debug -derivedDataPath ../../out/ios-app ARCHS=arm64 build 2>&1 | xcbeautify
```

Open the generated project in Xcode or install `out/ios-app/Build/Products/Debug-iphonesimulator/TemplateXDemo.app` on a booted simulator. For a device, first run `python3 tools/build_demo.py ios-device` and configure developer signing. Signing is disabled by default in the current configuration.

`TemplateXDemoTests` covers asynchronous event ordering, close during callback, close before initialization, direct Swift/C++ calls, event payloads, error rollback, list refresh, reset, text measurement, and instance isolation. Use an available simulator UDID:

```sh
set -o pipefail
xcodebuild -project TemplateXDemo.xcodeproj -scheme TemplateXDemo -destination 'platform=iOS Simulator,id=<UDID>' -derivedDataPath ../../out/ios-app test 2>&1 | xcbeautify
```

## Android

Requires JDK 17, Android SDK 35, and NDK 27.0.12077973. Set `ANDROID_HOME` and `ANDROID_NDK_HOME` to select installations.

```sh
python3 tools/build_demo.py android
cd examples/android
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n com.templatex.demo/.MainActivity
```

The default ABI is arm64-v8a. For an x86_64 emulator, run `python3 tools/build_demo.py android --android-abi x86_64` first. The script copies the JNI library into the platform library and shared JSON into demo assets; no sample copies are maintained manually.

The entry point is `app/src/main/java/com/templatex/demo/MainActivity.kt` (Kotlin may live under a `java` source directory). JNI static methods are in `platform/android/library`'s `com.templatex.android.Runtime`, with no Java intermediary. Gradle `:templatex` packages the platform library and JNI artifact. The Kotlin plugin is pinned to 2.0.21 with JDK/JVM 17; `onDestroy` closes Runtime. `assembleDebug` passed after the library split. The earlier Kotlin version passed API 35 emulator interaction and lint checks, but device interaction after the split and physical-device verification remain pending.

For the current asynchronous version, `./gradlew :app:connectedDebugAndroidTest :app:lintDebug` passed 16 tests and lint on an API 35 arm64 emulator (2026-09-28). Coverage includes ordering/thread affinity, independent errors, close cancellation, Activity lifecycle, NativeRenderer identity/clears/images and A2UI actions/delete/reset. Physical-device performance remains unmeasured. See `IMPLEMENTATION.md` for the complete cross-platform acceptance record.

## Core and symbol verification

```sh
cmake --preset host
cmake --build --preset host --parallel
ctest --preset host
python3 tools/check_exported_symbols.py out/cmake/host/lib/libTemplateX.dylib
python3 tools/check_yoga_symbols.py out/cmake/ios/lib/libTemplateX.a
```

## Current boundaries

- View, Row, Column, List, Text, Button, Image, Card, and a limited set of numeric styles are supported. Card is a single-child visual container; Image accepts URL, accessibility description, fit, and typed aspect ratio, while the host-provided platform loader fetches the image. Mobile projects aspect ratio into Yoga; Web projects it into CSS. The shared demo template does not yet display Image or Card. CSS strings are not accepted.
- The source now uses ANTLR expressions: `props`/`style` accept a whole-string `${...}` value, `$${...}` escapes it, and mixed-string interpolation is unsupported. Templates and data are separate. Event params are evaluated on click; renderers retain only a handle. The earlier `bind` and separate `layout` demo format has been replaced; other platform binaries need rebuilding before verification.
- Property and composition inputs use dependency indexing; unhit bindings with unchanged local scope reuse their evaluated values. Custom prop-only updates avoid structural expansion. Structural changes validate a detached candidate and coordinate by stable identity. All default platform commits consume typed mutations and retain views/DOM; full snapshots are explicit diagnostics and are never diffed.
- TextKit and StaticLayout feed native text measurements into mobile Yoga, including auto height. Web DOM performs its own text measurement and reflow. Rich text, baselines, and shared typography caches are not supported. Lists are not virtualized.
- Platform Runtime and measurers live under `platform`. Mobile demos use asynchronous Shell commits; Web/Electron now use a synchronous WASM document API and accumulate typed operations in a microtask before per-node React subscriptions update on the browser main event loop. iOS retains synchronous DocumentEngine for direct Swift/C++ calls. See the [platform guide](../platform/README.md).
- A2UI streaming, the builder, network requests, and business-host integration are out of scope. The demos verify a real four-platform integration loop, not production readiness.
