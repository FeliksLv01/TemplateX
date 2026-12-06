# TemplateX integration demos

## A2UI message demo (Web and Electron)

The page now has an **A2UI demo** switch. It feeds the shared [`a2ui-demo.json`](shared/a2ui-demo.json) sequence into a small TypeScript v0.9.1 Basic Catalog adapter. `createSurface` creates one surface, `updateDataModel` supplies its data, and `updateComponents` supplies a flat component graph. The adapter resolves the demonstrated absolute data paths and turns `Column`, `Text`, and `Button` into a TemplateX template input; the shared typed mutation pipeline updates persistent DOM nodes, with browser Flexbox layout.

Pressing **Update tasks** resolves the Button event context against the current data and produces a v0.9.1 client action envelope (the browser supplies the ISO timestamp). The page then simulates an Agent response with four `updateDataModel` messages. No server, STREAM transport, or RPC is involved. Repeated clicks show that event parameters are evaluated at click time. The existing DSL sample remains available via the **DSL demo** switch.

This adapter is intentionally a demonstration slice, not complete Basic Catalog conformance. It supports one surface, static and data-generated children, relative item paths, and a limited set of rendered components. Complete A2UI messages enter the TypeScript adapter; JSONL/SSE framing remains in the host (`src/a2ui-jsonl.ts`). When the generated template is unchanged, Web/Electron call `updateData` instead of reloading it. Unsupported inputs, functions, themes, multi-surface routing, streaming recovery, host authorization, and service integration remain outside this slice. iOS now has `TXA2UIEngine` as a reusable message-to-renderer entry point; the standalone iOS screen has not switched to A2UI.

The same `shared/card.json` flows through the native C++ runtime on mobile and the TypeScript runtime on Web/Electron. Android uses Kotlin, JNI, native Views, and Yoga; iOS uses Swift, UIKit, direct Swift/C++ interoperability, and Yoga. Web/Electron use generated TypeScript expression parsing and React/DOM/CSS Flexbox, without Yoga or absolute frame positioning.

## View, Text and remote Image sample

[`shared/view-text-image.json`](shared/view-text-image.json) exercises View background color, Text color/size/weight/alignment/line height/letter spacing, three image fit modes, a placeholder, `load`/`error` events, and buttons that replace the first image URL or request a missing image. Its three remote images are generic generated placeholders from `placehold.co`. Open Web with `http://127.0.0.1:4173/?images`; the iOS and Android demo homepages have a dedicated Image row. iOS can also launch directly with `--image-demo`, and Android accepts a boolean `imageDemo` intent extra. Network access is required. The iOS demo resolves SDWebImage 5.21.6 through Swift Package Manager, and the Android demo uses Glide 4.16.0; both implement the platform loader interface outside Core. Web uses native `<img>` loading.

## Mobile sample browser and virtual List

The iOS and Android app launchers open a sample list. Selecting a row opens its actual JSON template input in the native runtime. Rows include the original Daily Brief, typed List, 120-row virtual List, images, nested events, rounded Card, independent borders/corners, and layered shadows. The shared [`typed-list.json`](shared/typed-list.json) and [`virtual-list.json`](shared/virtual-list.json) select subcomponents by item `type`. The long fixture lets you scroll through a native UICollectionView or RecyclerView: Core creates a bounded window of cells, while adjacent native cells can be prefetched. Web exposes the same long fixture with `?virtual-list` and CSS Flexbox spacers. See [the List implementation record](../docs/list-preload-design.md) for measured coverage and remaining differences.

List uses the same `id`/`type`/`props`/`style` node shape as other components. Its `props.items` must resolve to an array. A List node supplies exactly one of `template` (legacy, at most 100 eager rows) or `cells` (typed, at most 10,000 indexed rows), and cannot also supply `children`. For `cells`, each item needs a unique nonempty `key` and a `type` present in the List's `cells` map; that map names a reusable `template.components` definition and supplies its declared props. `props.orientation` is `vertical` by default or `horizontal`. The TOML Catalog generates property/field ownership and render projections; the runtime still checks item keys, type selection, component arguments, and window budgets. Native renderers receive indexed cell metadata, not the original `items` array.

[`shared/nested-events.json`](shared/nested-events.json) exercises press capture, target, bubble, inner-button interception, and sibling isolation across nested View, Button, Image, and Text nodes. Open Web with `?events`; the same template input is used by iOS and Android renderer tests. Overlap tests move the later sibling View across half of the nested button after rendering: Web clicks DOM coordinates, Android sends touch events through an Activity-attached view tree, and iOS checks UIKit hit testing before dispatching the selected node event. The covered half must select the sibling; the exposed half must select the button. Launch the iOS demo with `--overlap-demo` to inspect this fixture and tap both halves on a simulator.

## Interactions

Initially the card shows a three-item list, text, two buttons, and two instances of the same `InfoPair` composition. `template.components.InfoPair` combines a Row with two Text nodes; the use sites pass separate typed `label` and `value` props from root data. The visible “组合组件 · 点击” value changes after “Modify text,” while “组合组件 · 列表” changes after “Refresh list.” This demonstrates reuse and per-instance binding without a native component factory. “Refresh list” also removes an old item, moves a retained-key item, inserts a new item, and updates the title and content height. “Reset” restores the initial JSON. Refresh is a local `set` action; it does not call a server.

Expressions are in the shared JSON, not hard-coded platform logic: the headline uses `??`, the list reads `data.items`/`item`, and the root gap uses `len(data.items) > 2 ? 12 : 8`. Repeatedly pressing the title-update button increments a counter through `${(data.clicks ?? 0) + 1}`. The status parameter reads the old counter in the same click; a ternary expression produces alternating odd/even messages.

Android also shows an expression-inspection panel under the card. It displays the template source and current headline/status returned by C++. Refresh replaces status too, so the text after refresh is not the previous edit-action result. The panel displays values but does not evaluate expressions. The other platforms share the template but do not yet have this panel.

## Prerequisites

Run the commands below from the TemplateX root unless a `cd` is shown. The scripts require Python 3, CMake 3.24+, Ninja and Clang. See the [build guide](../cmake/README.md) for SDK discovery, sanitizer and editor configuration.

```sh
python3 tools/sync_deps.py
```

The sync script pins and verifies dependency archive hashes. Mobile Core and the optional WASM benchmark use C++ template input/expression sources. Web generates its parser from the same grammar and uses the same TOML-generated component property projection.

## Web / Electron

The Demo renders through the public React `TemplateView` entry, using the same `platform/web/index.ts` exports as an independent package consumer. It no longer wires an engine callback to a renderer. The view owns engine setup/teardown; the host retains its application modes and A2UI delivery policy.

Requires Node.js 22.12+, npm, Java 17, and the pinned ANTLR tool from `python3 tools/sync_deps.py --web-parser`. Emscripten is only needed for optional WASM comparisons.

```sh
python3 tools/generate_expression_ts.py --check
npm ci --prefix platform/web
npm ci --prefix examples/web
cd examples/web
npm run web          # http://127.0.0.1:4173
# In another terminal, from examples/web:
npm run electron:dev # Starts Vite and Electron with React hot reload; do not occupy port 4173 twice.
```

Production build and desktop launch:

```sh
npm run build       # Produces a TypeScript/React/CSS bundle.
npm run electron    # Builds and loads dist in Electron.
```

Electron disables Node integration and enables context isolation and sandboxing. Pages cannot open arbitrary new windows or navigate freely. Web and Electron share one React page, TypeScript runtime, sample, and test suite; there are not two renderer implementations. Development and production runners are available, but no signed installer is built yet.

UI regression tests require Vite to be running for Web and use locally installed Google Chrome:

```sh
npm test
node test.mjs --electron
```

Tests cover the initial three items, both reusable-composition instances and their updates, text editing, refresh to two items, height changes, reset, and width changes. Screenshots are written to `out/evidence`.

## iOS

Requires Xcode 15+, XcodeGen and xcsift. The default build targets an arm64 simulator. `App.swift` uses the public `TXView` entry point; its internal `TXTemplateRender` assembles the existing `TXTemplateEngine` and native renderer. `TXTemplateEngine` commits Shell updates on display frames. The synchronous `TXSynchronousTemplateEngine` is available through Testing SPI for direct Swift/C++ tests. Apple's integration uses a Clang module, a small C++ facade, and asynchronous C callbacks—no Objective-C++ screen implementation.

For simulator UI regressions, run one test session per simulator with `-parallel-testing-enabled NO -test-timeouts-enabled YES -default-test-execution-time-allowance 120 -maximum-test-execution-time-allowance 180`. Keep the original gesture and visibility assertions. If XCTest cannot launch its runner or synthesize an event, capture the failure and restart the affected simulator before rerunning; a timeout is not a pass.

```sh
python3 tools/build_apple_xcframework.py
cd examples/ios
xcodegen generate
set -o pipefail
xcodebuild -project TemplateXDemo.xcodeproj -scheme TemplateXDemo -sdk iphonesimulator -configuration Debug -derivedDataPath ../../out/ios-app ARCHS=arm64 build 2>&1 | xcsift -f toon
```

Open the generated project in Xcode or install `out/ios-app/Build/Products/Debug-iphonesimulator/TemplateXDemo.app` on a booted simulator. The SDK script builds both device and simulator arm64 XCFramework slices, including Core and Swift/UIKit binaries. The demo builds the TemplateX Swift target against the Core archive for the selected SDK and links the RichTextView SwiftPM product for structured inline content. The standalone XCFramework uses TextKit for RichText. For device installation configure developer signing; signing is disabled by default. Intel simulators are not packaged.

`TemplateXDemoTests` covers asynchronous event ordering, close during callback, close before initialization, direct Swift/C++ calls, event payloads, error rollback, list refresh, reset, text measurement, and instance isolation. Use an available simulator UDID:

```sh
set -o pipefail
xcodebuild -project TemplateXDemo.xcodeproj -scheme TemplateXDemo -destination 'platform=iOS Simulator,id=<UDID>' -derivedDataPath ../../out/ios-app test 2>&1 | xcsift -f toon
```

## Android

Requires JDK 17, Android SDK 35, and NDK 27.0.12077973. Set `ANDROID_HOME` and `ANDROID_NDK_HOME` to select installations.

```sh
python3 tools/build_demo.py android
cd examples/android
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n com.templatex.demo/.DemoListActivity
```

The default ABI is arm64-v8a. For an x86_64 emulator, run `python3 tools/build_demo.py android --android-abi x86_64` first. The script copies the JNI library into the platform library and the card JSON into demo assets. The image sample is also checked in as an asset.

`DemoListActivity.kt` is the launcher and `MainActivity.kt` renders a selected template input (Kotlin may live under a `java` source directory). JNI static methods are in `platform/android/library`'s `com.templatex.android.TXTemplateEngine`, with no Java intermediary. Gradle `:templatex` packages the platform library and JNI artifact. The Kotlin plugin is pinned to 2.0.21 with JDK/JVM 17; `MainActivity` uses `TXView`; `onDestroy` closes the view before releasing the host image loader. API 35 emulator instrumentation and lint have been run for the current version; physical-device performance remains unmeasured.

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

- View, Row, Column, List, Text, Button, Image, Card, and a limited set of styles are supported. Card is a single-child visual container; Image accepts URL/src, fit/mode, placeholder, accessibility description, typed aspect ratio, and target-only `load`/`error` events. Mobile projects aspect ratio into Yoga; Web projects it into CSS. General CSS strings are not accepted; colors use `#RRGGBB`.
- The source now uses template expressions: `props`/`style` accept a whole-string `${...}` value, `$${...}` escapes it, and mixed-string interpolation is unsupported. Templates and data are separate. Event params are evaluated on click; renderers retain only a handle. The earlier `bind` and separate `layout` demo format has been replaced; other platform binaries need rebuilding before verification.
- Property and composition inputs use dependency indexing; unhit bindings with unchanged local scope reuse their evaluated values. Custom prop-only updates avoid structural expansion. Structural changes validate a detached candidate and coordinate by stable identity. All default platform commits consume typed mutations and retain views/DOM; full snapshots are explicit diagnostics and are never diffed.
- TextKit and StaticLayout feed native text measurements into mobile Yoga, including auto height. Web DOM performs its own text measurement and reflow. Apple shares measured sizes across engine instances through a bounded cache. Typed `cells` Lists use bounded window creation and native holder reuse; legacy inline-template Lists remain eager.
- Platform Runtime and measurers live under `platform`. Mobile demos use asynchronous Shell commits; Web/Electron now use a synchronous TypeScript template input API and accumulate typed operations in a microtask before per-node React subscriptions update on the browser main event loop. iOS retains synchronous TXSynchronousTemplateEngine for direct Swift/C++ calls. See the [platform guide](../platform/README.md).
- A2UI streaming, the builder, arbitrary network requests, and business-host integration are out of scope. Image resources load over HTTPS in the demos. The demos verify a cross-platform integration loop, not production readiness.

## Example theme sample

Select “主题色与字号” in either native sample list, launch iOS with `--theme-demo`, or open Web `?theme`. “深浅色” switches Example color snapshots and “字号” toggles a 1.25 font scale. Click the sample action before switching to check state retention. The sample uses a shared, synthetic theme fixture and global SDK configuration; see [theme design](../docs/theme-design.md) for production provider integration and scaling ownership. Standard A2UI theme-message mapping remains outside the A2UI adapter slice described above.
