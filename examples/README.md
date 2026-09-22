# Four-platform card demo

The same `shared/card.json` flows through C++/RapidJSON, data binding, Yoga, and platform views. Android uses Kotlin, JNI, and native Views; iOS uses Swift and UIKit with direct Swift/C++ interoperability; Web/Electron use WASM, React, Vite, and TypeScript. Card nodes are absolutely positioned using Yoga frames, without a second CSS Flex layout pass.

## Interactions

Initially the card shows a three-item list, text, and two buttons. “Modify text” updates data and rebinds it. “Refresh list” removes an old item, moves a retained-key item, inserts a new item, and updates the title and content height. “Reset” restores the initial JSON. Refresh is a local `set` action; it does not call a server.

Expressions are in the shared JSON, not hard-coded platform logic: the headline uses `??`, the list reads `data.items`/`item`, and the root gap uses `len(data.items) > 2 ? 12 : 8`. Repeatedly pressing the title-update button increments a counter through `${(data.clicks ?? 0) + 1}`. The status parameter reads the old counter in the same click; a ternary expression produces alternating odd/even messages.

Android also shows an expression-inspection panel under the card. It displays the template source and current headline/status returned by C++. Refresh replaces status too, so the text after refresh is not the previous edit-action result. The panel displays values but does not evaluate expressions. The other platforms share the template but do not yet have this panel.

## Prerequisites

Run the commands below from the TemplateX root unless a `cd` is shown. The current scripts target macOS/Apple Silicon and require Python 3, GN, Ninja, and Clang. Set `GN` to select a GN executable.

```sh
python3 tools/sync_deps.py
```

The sync script pins and verifies dependency archive hashes. Mobile core and WASM compile the same C++ sources.

## Web / Electron

Requires Node.js 22.12+, npm, and an activated Emscripten SDK (4.0.15 was verified locally).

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

Tests cover the initial three items, text editing, refresh to two items, height changes, reset, and width changes. Screenshots are written to `out/evidence`.

## iOS

Requires Xcode 15+ with Swift/C++ interoperability, XcodeGen, xcbeautify, and a JDK for expression generation. The default build targets an arm64 simulator. `App.swift` implements UIKit; `platform/apple/swift/AsyncCardEngine.swift` commits Shell snapshots on the main thread. The synchronous CardEngine remains for direct Swift/C++ calls and unit tests. Apple's integration uses a Clang module, a small C++ facade, and asynchronous C callbacks—no Objective-C++ screen implementation.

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

For the asynchronous version, `./gradlew :app:connectedDebugAndroidTest :app:lintDebug` passed four tests and lint on an API 35 arm64 emulator. Coverage includes ordering/thread affinity, separate error notification, close cancellation, and Activity creation/destruction. Visual and physical-device acceptance for this version is still pending.

## Core and symbol verification

```sh
gn gen out/Default
ninja -C out/Default templatex_shared layout_smoke_test
out/Default/layout_smoke_test
python3 testing/card_test.py
python3 tools/check_exported_symbols.py out/Default/libTemplateX.dylib
python3 tools/check_yoga_symbols.py out/ios/obj/platform/common/libTemplateX.a
```

## Current boundaries

- Only View, Row, Column, List, Text, Button, and a limited set of numeric styles are supported. CSS strings are not accepted.
- The source now uses ANTLR expressions: `props`/`style` accept a whole-string `${...}` value, `$${...}` escapes it, and mixed-string interpolation is unsupported. Templates and data are separate. Event params are evaluated on click; renderers retain only a handle. The earlier `bind` and separate `layout` demo format has been replaced; other platform binaries need rebuilding before verification.
- Clicks currently reevaluate and relayout the entire card; platform views are reused by key. Fine-grained dependency-driven updates are not yet complete.
- TextKit, StaticLayout, and DOM feed native text measurements back into layout, including auto height. Rich text, baselines, and shared typography caches are not supported. Lists are not virtualized.
- Platform Runtime and measurers live under `platform`. All four demos use asynchronous Shell commits. iOS retains synchronous CardEngine for direct Swift/C++ calls; Web/Electron WASM tasks still run on the browser main event loop. See the [platform guide](../platform/README.md).
- A2UI streaming, the builder, network requests, and business-host integration are out of scope. The demos verify a real four-platform integration loop, not production readiness.
