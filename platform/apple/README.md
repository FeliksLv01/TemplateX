# Apple integration

## Binary SDK delivery

Run `python3 tools/build_apple_xcframework.py` from the repository root (Xcode,
XcodeGen, xcbeautify, CMake/Ninja and synced dependencies are required). Outputs
are `out/apple-sdk/TemplateXCore.xcframework` and
`out/apple-sdk/TemplateXApple.xcframework`: two modules delivered together, with
static Core and Swift/UIKit implementation binaries. Both contain iOS device
arm64 and Apple Silicon simulator arm64 slices; Intel simulators are not included.
Core includes only the public bridge headers and their required dependencies,
not engine implementation sources. Swift framework interfaces are emitted for
distribution. Hosts link both bundles without embedding them, enable Swift/C++
interoperability and C++20, and link libc++. Image loading remains host-provided.
No Core source/build paths are required in the consuming Xcode project.

The SDK script owns native contract checking, Release compilation, private Yoga
symbol checks, archives, independent textual Swift interface checks and XCFramework assembly. All xcodebuild output passes
through xcbeautify with failure status preserved. `manifest.json` records the
source revision and dirty state. The Demo now consumes these binary bundles;
build them before `xcodegen generate` in `examples/ios`. Previous generated bundles
are moved into `previous-*` directories under the output root before replacement,
so obsolete slices cannot leak into the current bundles and old artifacts remain recoverable.

The hosted XCTest target imports but does not separately link these static
bundles. Its Debug app host force-loads the SDK binaries so test-only APIs remain
available from that single Core instance. Linking Core into both the host and
test bundle would duplicate process-wide logging state. This test-host rule does
not require ordinary application hosts to force-load the SDK.

Intel simulator slices and compatibility with other
Xcode versions are not established by the current packaging validation. Consult
the recorded Xcode version in the manifest when sharing binary artifacts.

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

`TXLogging.setLogCallback` registers the host's own logger through the
common C logging boundary. Its closure receives `TXLogLevel.warning` or `.error`
and an owned Swift String decoded from explicit-length UTF-8 bytes. There is no
default output, storage, upload, or separate logging system. Pass nil to disable.
The returned Bool reports native registration success; failure leaves the old
callback active. Swift allocation failure and process crashes are not recoverable
through this API.

The callback is synchronous on the emitting thread and may run concurrently.
Its type is `@Sendable`; it must be prompt and must not directly access UIKit or
main-actor state. Register at host initialization and forward to the host's
thread-safe logger. Do not capture a screen/controller as the owner of this
process-wide callback. Closing an individual document does not unregister it.

The common boundary retains the Swift callback context until replacement/disable
and the final in-flight call have completed. Registration transfers ownership on
both success and failure; release may run on any thread. Reentrant unregister is
supported without dispatching to another queue. The closure is nonthrowing; this
does not intercept Swift traps or Objective-C exceptions. Normal operation errors
still reach the document's existing error interface independently of logging.

## Document integration

`templatex::Runtime` is a synchronous diagnostic facade retaining the shared C handle through RAII. Swift calls load/updateData/dispatch/render directly; the facade reuses the C boundary's same-handle reentry guard and copies responses into owned std::string values. Its out-of-line noexcept methods catch escaping C++ failures; allocation failure while copying a response returns empty output, which Swift rejects. Copies share the same handle and must be serialized; TXDocumentEngine uses MainActor. A2UIProcessor follows the same ownership rules, and failed reset preserves the old processor. Fatal dependency allocation failures, native signals and Swift traps are not recoverable. Production rendering uses the typed asynchronous path below.

The internal layout coordinator is `templatex::LayoutRuntime`, distinct from the public Runtime. `testing/runtime_interop_test.cc` references both interfaces and checks type distinction, shared ownership, and destruction. It passed host and ASan/UBSan tests, guarding against same-named types across translation units causing ODR or destruction errors.

The iOS screen lives in `examples/ios/App.swift`; persistent UIKit rendering lives
in the platform library's `swift/NativeRenderer.swift`. The synchronous bridge and
debug/compatibility snapshot models remain in `swift/DocumentEngine.swift`.

`swift/A2UIDocumentEngine.swift` is the iOS A2UI entry point for hosts such as a chat cell. Its `applyMessage` method accepts one complete v0.9.1 message after the host has handled SSE/JSONL framing. It maps the generated document to `TXAsyncDocumentEngine`, using `updateData` when the template is unchanged, and exposes click-time action context for the host to authorize and deliver. It does not open a model connection or parse raw stream fragments. The standalone iOS demo screen still uses the DSL sample; the A2UI entry point is covered by XCTest.

`TXImageLoader` is a Swift platform protocol in `swift/NativeImageView.swift`. A host supplies URL resolution, network/cache/decoding, and a cancellable load task. `TXNativeImageView` applies the resolved fit and accessibility description, cancels stale requests, and never asks C++ to fetch an image. The demo supplies `TXSDWebImageLoader` backed by SDWebImage for HTTPS images; it reports main-image load/error through the document event handles.

`TXNativeCardView` owns Card's default rounded surface, outline, and shadow. Its
content is now a real child UIView with a parent-relative Yoga frame.

## Typed asynchronous rendering (2026-09-28)

`TXAsyncDocumentEngine()` defaults to ordered typed operations. Set `onBatch` before
loading and pass each batch to `TXNativeRenderer.apply`. The Apple C boundary uses
the same operation encoder as Android; it owns the encoded string for the callback
duration and Swift immediately decodes owning values. It does not encode a tree,
and DiffSnapshot has been removed. `TXRenderOperation.property`
distinguishes missing/removal from an explicit TXJSONValue.null.

TXNativeRenderer owns UIKit nodes, resolved props/style and parent/child relations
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
in both TXAsyncDocumentEngine and TXA2UIDocumentEngine. Both default to typed batches.
`TXDocumentEngine` retains synchronous snapshots for interop/debug tests.
These are diagnostic exports, not a second production diff path.

## A2UI typed host integration

Create `TXA2UIDocumentEngine()` and `TXNativeRenderer(host:engine:imageLoader:)` using
the A2UI initializer. Forward `onBatch` to the renderer's throwing `apply` method.
The same UIKit renderer consumes structural/property/event/layout operations for
DSL and A2UI; no rendered-tree snapshot is generated by the default A2UI path.

Set `onAction` to receive encoded v0.9.1 client actions. TXNativeRenderer checks
current UIView identity and disabled state before dispatching a component ID to
the existing A2UI processor. The processor evaluates context at click time; the
host still authorizes and transports the action. This preserves the adapter's
component-ID event route, rather than inventing synthetic DSL event handles.

On `onDeleted`, close the current TXNativeRenderer and release its views/images.
Create another renderer before consuming a new Surface's batches. The entry point
closes its old async engine *before* this callback, discarding in-flight commits;
a later Surface uses a fresh engine and initial mount. `reset()` follows the same
lifecycle. `close()` is terminal and clears callbacks; later applyMessage/action
calls throw. Hosts must close both entry point and renderer on teardown.

Consumer failure closes both the async engine and A2UI entry point and reports
through `onError`; hosts release the renderer there. There is no automatic remount
or retry protocol. The existing input-document adapter and its supported Basic
Catalog subset are unchanged. This is not full A2UI conformance or a transaction
spanning the input adapter and asynchronous layout/application.

NativeRendererTests covers real Shell-to-UIKit hierarchy, relative frames, moves,
deletion/recreation, root replacement, events, stale View rejection, typed null
vs removal, custom creation, image lifetime and consumer-failure shutdown.
