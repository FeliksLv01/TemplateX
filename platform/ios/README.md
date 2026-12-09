# Apple integration

Each Shell assigns Engine and Layout to the same worker, selected round-robin from two process-wide serial GCD queues. Each queue uses user-initiated QoS and a per-work-item autorelease pool. Queue-specific data identifies the active runner even when GCD changes threads. Closing a view schedules its actor teardown while other views continue using the queue.

## Binary SDK delivery

Run `python3 tools/build_apple_xcframework.py` from the repository root (Xcode, XcodeGen, xcsift, CMake/Ninja and synced dependencies are required). The only distributed module is `out/apple-sdk/TemplateX.xcframework`.

Each slice is a static framework containing both the C++ runtime (including private Yoga) and the Swift/UIKit implementation. Supported slices are iOS device arm64 and iOS simulator arm64; x86_64 is not packaged. The deployment target is iOS 15.0.

Consumers link the single bundle without embedding it, link libc++, and use:

```swift
import TemplateX
```

`TemplateXCore` remains a private build-time Clang module. Its headers, module map and source paths are not distributed or required by consumers. Public Swift interfaces must not import it or CxxStdlib. The build verifies both slices using an isolated Swift consumer, without C++ interoperability flags or private header search paths, and forces textual interface loading rather than relying on precompiled Swift modules. Image loading remains a host-provided capability.

The script checks native contracts, Release Core builds and private Yoga symbols, archives the Swift layer, combines the static archives, checks interfaces and consumer links, then assembles the XCFramework. `manifest.json` records source revision, dirty state, platform slices and the single static module. Previous generated bundles are moved to `previous-*` directories only after the replacement has passed validation. Earlier two-bundle outputs are retired there as well.

The hosted XCTest target imports the SDK without separately linking it. Its Debug app host force-loads the single SDK archive so test-only APIs resolve from the same Core instance, including process-wide logging state. Ordinary application hosts do not need force-load.

The packaging boundary follows Lynx's single primary engine entry rather than exposing the internal C++/platform split to consumers. The corresponding reference is `platform/darwin/ios/lynx/Podspecs.gni` and its `Framework` entry. TemplateX retains its own Swift/UIKit implementation and host-provided image loader; it does not introduce a scripting runtime.

## Local CocoaPods consumer

After generating the SDK above, a CocoaPods host can declare `pod 'TemplateX', :path => '../TemplateX'` using the checkout path relative to its Podfile. The podspec links the same generated static XCFramework and libc++; it does not compile Core or expose private headers to the host. Consumers still use `import TemplateX` and do not enable C++ interoperability. Rebuild the SDK after changing its source before installing the pod.

## Public iOS API

`TemplateView` is the application-facing UIView. It owns an internal `TemplateRender`, which assembles the existing engine, component registry and UIKit renderer for one view. Applications do not wire their own batch callback to use this entry point.

```swift
import TemplateX

let templateView = TemplateView(frame: container.bounds, imageLoader: imageLoader)
container.addSubview(templateView)
templateView.onRendered = { size in
    // Update the host's height constraint if needed, or use intrinsic height.
}
templateView.onError = { message in
    // Present or log the error according to host policy.
}
templateView.loadTemplate(templateJSON)
templateView.updateData(patchJSON)
```

The view uses its bounds width. A load requested before positive width is available waits for layout, preserving subsequent data patches in order. Width changes resize the same engine and retain component identity. Intrinsic height follows the latest committed rendering size. A temporary removal from the view hierarchy does not destroy the instance. Call `close()` when permanently disposing it; deinitialization also closes it. Close is terminal and cancels render/image resources, including late callbacks. Custom components can be registered through `registerComponent` or `registerCatalogComponent` before loading.

`TemplateEngine` and `NativeRenderer` remain lower-level integration APIs for specialized hosts. `TemplateRenderSnapshot` is opt-in diagnostic output. The synchronous `TemplateSynchronousEngine` is available only through the `Testing` SPI, and `TemplateA2UIEngine` is a separate optional protocol adapter.

The internal Core execution type is `TemplateAssembler` in `core/renderer/template_assembler.h/.cc`. Shell and renderer responsibilities are unchanged. The naming follows Lynx's `LynxView` / `LynxTemplateRender` / `LynxShell` / `TemplateAssembler` ownership boundaries; TemplateX keeps its existing JSON and expression execution model.

## Current validation (2026-10-27)

- Xcode 27.1 Release SDK build: device arm64 and simulator arm64, packaged as one static `TemplateX.xcframework`.
- Both public Swift textual interfaces omit private Core/Cxx modules and the synchronous testing engine. Isolated pure Swift consumers linked successfully for both platforms with fresh module caches and no C++ interoperability setting.
- The iOS Demo links only the single SDK bundle, with no Core source/header search paths and no C++ interoperability setting. On an iPhone 18 Pro simulator running iOS 27.0, all 51 SDK-hosted unit tests passed, including five TemplateView facade tests for data updates, native events, deferred layout, reparenting, closure and resource release, plus the renamed template APIs and synchronous Testing SPI coverage. Xcode reported three existing test/deprecation warnings.
- Actual Demo UI regression passed: theme changes preserve state and relayout; both Scroll axes move within fixed viewports; the typed List appears on first entry, reset and reentry; the 120-row List scrolls to the last row and back. The Scroll/typed List test passed in two consecutive completed runs. An earlier XCTest event-synthesis timeout did not recur after restarting the simulator and running serially with test timeouts enabled; all original gesture and visibility assertions were retained.
- Core host regression: 26 tests passed; standalone installed CMake Core/Expression consumers linked and executed. C export and private Yoga symbol checks passed.
- Web production build, full renderer/input/A2UI regression, seven codegen tests and generated contract checks passed after the Core/Web naming migration.
- Android arm64 JNI, APK assembly and library lint passed after the shared Core/adapter rename; device UI instrumentation was not rerun.

Physical-device execution, optional WASM builds and additional Xcode-version compatibility were not rerun for this change. The SDK manifest records the source revision and marks the current working tree as dirty until committed.

The earlier validation records below describe the previous packaging format and remain historical evidence. Current single-bundle validation is recorded above.

Validation (2026-10-08): the SDK export command passed with Xcode 27.0; both
arm64 interfaces passed `swift-frontend -typecheck-module-from-interface` against
only exported Core headers. The XCFramework-consuming Demo passed an unsigned
generic iOS Release build and all 37 hosted unit tests on the iOS 26.5 simulator
`C8BD0397-7204-4120-BF1C-AD06BFCB98A4`. Existing host C ABI export checks,
19 sanitizer tests and installed Core/expression package consumers also passed.
No new component behavior was introduced.

Physical-device regression (2026-10-08): the XCFramework-consuming Demo was
development-signed using the host's existing team profile, installed and tested
on iPhone 12 / iOS 27.0 (24A437). `xcodebuild test` passed all 40 tests: 37 hosted
unit tests and three XCUITest flows, with zero failures or skipped tests. UI
coverage includes home navigation, vertical/horizontal Scroll, typed List first
cells/reset/re-entry, horizontal image selection and retained state after
scrolling away/back, stress-list prepend/reorder/grow controls, and scrolling a
120-row list to its last row and back. Eleven retained screenshots were exported;
selection and last-row screenshots were visually inspected. This is not a
pixel-diff or all-device compatibility claim. The test report is at
`out/ios-xcframework-physical/Logs/Test/Test-TemplateXDemo-2026.10.08_12-51-37-+0800.xcresult`.
To repeat on a connected device, use the Demo scheme with its physical-device
destination and host-local signing overrides (`CODE_SIGNING_ALLOWED=YES`,
automatic signing, the host's development team and identity), preserving
`pipefail` and piping xcodebuild through xcbeautify. No personal team identifier
is checked into the project.

This directory provides Swift/C++ interoperability. `module.modulemap` imports `templatex_swift.h` as the `TemplateXCore` module. Xcode uses `SWIFT_OBJC_INTEROP_MODE = objcxx`, and the C++ standard matches the core at C++20. iOS has been verified; a native macOS renderer is not provided yet.

## Host logging

`TemplateLogging.setLogCallback` registers the host's own logger through the
common C logging boundary. Its closure receives `TemplateLogLevel.warning` or `.error`
and an owned Swift String decoded from explicit-length UTF-8 bytes. There is no
default output, storage, upload, or separate logging system. Pass nil to disable.
The returned Bool reports native registration success; failure leaves the old
callback active. Swift allocation failure and process crashes are not recoverable
through this API.

The callback is synchronous on the emitting thread and may run concurrently.
Its type is `@Sendable`; it must be prompt and must not directly access UIKit or
main-actor state. Register at host initialization and forward to the host's
thread-safe logger. Do not capture a screen/controller as the owner of this
process-wide callback. Closing an individual template instance does not unregister it.

The common boundary retains the Swift callback context until replacement/disable
and the final in-flight call have completed. Registration transfers ownership on
both success and failure; release may run on any thread. Reentrant unregister is
supported without dispatching to another queue. The closure is nonthrowing; this
does not intercept Swift traps or Objective-C exceptions. Normal operation errors
still reach the instance's existing error interface independently of logging.

## Internal runtime bridge

`templatex::Runtime` is a synchronous diagnostic facade retaining the shared C handle through RAII. Swift calls load/updateData/dispatch/render directly; the facade reuses the C boundary's same-handle reentry guard and copies responses into owned std::string values. Its out-of-line noexcept methods catch escaping C++ failures; allocation failure while copying a response returns empty output, which Swift rejects. Copies share the same handle and must be serialized; TemplateSynchronousEngine uses MainActor. A2UIProcessor follows the same ownership rules, and failed reset preserves the old processor. Fatal dependency allocation failures, native signals and Swift traps are not recoverable. Production rendering uses the typed asynchronous path below.

The internal layout coordinator is `templatex::LayoutRuntime`, distinct from the public Runtime. `testing/runtime_interop_test.cc` references both interfaces and checks type distinction, shared ownership, and destruction. It passed host and ASan/UBSan tests, guarding against same-named types across translation units causing ODR or destruction errors.

The iOS screen lives in `examples/ios/App.swift`; persistent UIKit rendering lives
in the platform library's `renderer/NativeRenderer.swift`. The synchronous bridge remains in `api/TemplateSynchronousEngine.swift` under Testing SPI.
Public diagnostic models live independently in `api/TemplateRenderSnapshot.swift` and `api/TemplateJSONValue.swift`.

`api/TemplateA2UIEngine.swift` is the iOS A2UI entry point for hosts such as a chat cell. Its `applyMessage` method accepts one complete v0.9.1 message after the host has handled SSE/JSONL framing. It maps the generated template to `TemplateEngine`, using `updateData` when the template is unchanged, and exposes click-time action context for the host to authorize and deliver. It does not open a model connection or parse raw stream fragments. The standalone iOS demo screen still uses the DSL sample; the A2UI entry point is covered by XCTest.

`TemplateImageLoader` is a Swift platform protocol in `api/TemplateImageLoader.swift`. A host supplies URL resolution, network/cache/decoding, and a cancellable load task. `NativeImageView` applies the resolved fit and accessibility description, cancels stale requests, and never asks C++ to fetch an image. The demo supplies `SDWebImageLoader` backed by SDWebImage for HTTPS images; it reports main-image load/error through the template event handles.

`NativeCardView` owns Card's default rounded surface, outline, and shadow. Its
content is now a real child UIView with a parent-relative Yoga frame.

## Typed asynchronous rendering (2026-09-28)

`TemplateEngine()` defaults to ordered typed operations. Set `onBatch` before
loading and pass each batch to `NativeRenderer.apply`. The Apple C boundary lends operation and value records for the callback duration.
The public Swift handler receives owning values. `RenderOperation.property`
distinguishes missing/removal from an explicit TemplateJSONValue.null.

NativeRenderer owns UIKit nodes, resolved props/style and parent/child relations
on MainActor. Moves retain UIView identity; deletion/close releases image requests.
Temporary window detachment does not cancel renderer-owned image requests. Buttons
read current event handles only if the callback's UIView is still the current
node, preventing detached old buttons from dispatching a recreated node's handle.
Position-only frame changes do not rebuild the text layout. The host positions
its container using `renderer.size` and closes both engine and renderer at teardown.

The throwing `onBatch` boundary closes the engine and reports consumer/decode
failure, rather than continuing dependent deltas after partial application. No
automatic remount/replay/ACK protocol is introduced. Host error callbacks remain
separate from operation results. The existing Core FIFO runner and callback
ownership rules are unchanged; no extra Swift tasks or actors were introduced.

`debugSnapshots: true` explicitly preserves old snapshot regression coverage
in both TemplateEngine and TemplateA2UIEngine. Both default to typed batches.
`TemplateSynchronousEngine` retains synchronous snapshots for interop/debug tests.
These are diagnostic exports, not a second production diff path.

## A2UI typed host integration

Create `TemplateA2UIEngine()` and `NativeRenderer(host:engine:imageLoader:)` using
the A2UI initializer. Forward `onBatch` to the renderer's throwing `apply` method.
The same UIKit renderer consumes structural/property/event/layout operations for
DSL and A2UI; no rendered-tree snapshot is generated by the default A2UI path.

Set `onAction` to receive encoded v0.9.1 client actions. NativeRenderer checks
current UIView identity and disabled state before dispatching a component ID to
the existing A2UI processor. The processor evaluates context at click time; the
host still authorizes and transports the action. This preserves the adapter's
component-ID event route, rather than inventing synthetic DSL event handles.

On `onDeleted`, close the current NativeRenderer and release its views/images.
Create another renderer before consuming a new Surface's batches. The entry point
closes its old async engine *before* this callback, discarding in-flight commits;
a later Surface uses a fresh engine and initial mount. `reset()` follows the same
lifecycle. `close()` is terminal and clears callbacks; later applyMessage/action
calls throw. Hosts must close both entry point and renderer on teardown.

Consumer failure closes both the async engine and A2UI entry point and reports
through `onError`; hosts release the renderer there. There is no automatic remount
or retry protocol. The existing input-template adapter and its supported Basic
Catalog subset are unchanged. This is not full A2UI conformance or a transaction
spanning the input adapter and asynchronous layout/application.

NativeRendererTests covers real Shell-to-UIKit hierarchy, relative frames, moves,
deletion/recreation, root replacement, events, stale View rejection, typed null
vs removal, custom creation, image lifetime and consumer-failure shutdown.

## Borrowed UIKit batches and viewport scheduling

The default TemplateView renderer consumes Apple operation and value buffers during the
Core callback. Primitive setters read borrowed records directly. Swift retains
strings used by component state and decodes composite values for their consumers.
A registered public `onBatch` handler receives an owning array that can outlive
the callback. Custom components retain their raw inputs.

Each renderer can retain 32 detached views per built-in container, text, image,
or card type. Deletion cancels image requests and removes gesture and painter
state before recycling. A recreated key receives a different view from the one
just deleted for that key. Renderer closure and application memory warnings
drain the pool. Both Apple measurement callbacks share a 512-entry LRU of sizes
keyed by the exact UTF-8 bytes, typography fields, and both Yoga constraint modes and defined bounds.
Core borrows the typed fields for each synchronous measurement. Android JNI and legacy C callers
can continue to use the JSON callback. Lynx resolves text properties in
`core/renderer/dom/fiber/text_element.cc` and measures on each platform in
`core/renderer/ui_wrapper/layout/ios/text_layout_darwin.mm` and
`core/renderer/ui_wrapper/layout/android/text_layout_android.cc`. TemplateX passes the resolved
fields of its single text leaf; its JSON grammar has no inline styled child runs.

The reference path runs through Lynx `core/renderer/dom/element.cc`,
`core/renderer/ui_wrapper/layout/layout_context.cc`,
`core/renderer/ui_wrapper/painting/ios/painting_context_darwin.mm`, and
`platform/darwin/ios/lynx/ui/list/container/LynxUIListContainer.mm`.
TemplateX checks the current collection layout against the children delivered by
its bounded JSON list window. Missing visible rows request a window immediately
and expedite ready main-thread commits. Adjacent-row preloading keeps its
display-link budget.

On the iPhone 18 Pro simulator (iOS 27.0), 25 fresh mounts of the synthetic
240-row text list measured 0.60 ms P50 and 1.45 ms P95 from setting the scroll
offset at row 8 to observing its view attached to the destination cell. Each
mount began with seven rows in the Core window. This measures UIKit attachment
in the simulator. Physical display presentation latency remains unmeasured.

### Headless list and template prefetch

```swift
TemplatePrefetcher.prefetch(key: rowID, json: json, width: width) { ready in
    // Optionally record whether preparation succeeded.
}

// When the row becomes visible:
view.loadTemplate(json, prefetchKey: rowID)
```

For synchronous mounting, load after successful completion, with the same JSON, width and
theme on a fresh view. Loading earlier starts the normal async path immediately. A serial
user-initiated queue prepares the assembler, Yoga layout and flattened batch independently of
mounted views. Memory warnings clear all entries and invalidate pending work.

The layout and painting boundaries correspond to Lynx
`core/shell/lynx_shell.cc`, `core/renderer/dom/element_manager.cc`,
`core/renderer/ui_wrapper/layout/layout_context.cc` and
`core/renderer/ui_wrapper/painting/ios/painting_context_darwin.mm`.
TemplateX keeps the first JSON render batch in memory until a UIKit host consumes it.

## Host actions

`TemplateView` and `TemplateEngine` expose `onAction` and `registerActionHandler(_:handler:)` on the main thread. Each `TemplateActionEvent` contains `type`, `paramsJSON`, `targetID` and `eventType`. Registration replaces the previous handler for that name. Closing the engine releases all handlers. UIKit attaches a long-press recognizer to a bound view and dispatches once at `.began`.

```swift
view.registerActionHandler("track") { event in
    analytics.record(event.type, parametersJSON: event.paramsJSON)
}
```

See the [event syntax and dispatch order](../../docs/public-api.md#native-template-events-and-host-actions).
