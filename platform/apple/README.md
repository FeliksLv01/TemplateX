# Apple integration

This directory provides Swift/C++ interoperability. `module.modulemap` imports `templatex_swift.h` as the `TemplateXCore` module. Xcode uses `SWIFT_OBJC_INTEROP_MODE = objcxx`, and the C++ standard matches the core at C++20. iOS has been verified; a native macOS renderer is not provided yet.

`templatex::Runtime` owns TemplateDocument through RAII without exposing Yoga or ANTLR types. Swift calls load/updateData/dispatch/render directly. Input and batched snapshots remain JSON; this path does not pass through a C ABI or Objective-C++. The returned `std::string` owns its data, which Swift immediately converts into its own String/Data. Copies of the facade share the same document, so calls must be serialized; the demo's `@MainActor DocumentEngine` enforces that requirement. The document runtime converts normal evaluation and validation failures into JSON errors, which Swift maps to Error. C++ exceptions must not cross the language boundary. This is not yet a full production RenderBatch interface and does not promise recovery from out-of-memory failures.

The internal layout coordinator is `templatex::LayoutRuntime`, distinct from the public Runtime. `testing/runtime_interop_test.cc` references both interfaces and checks type distinction, shared ownership, and destruction. It passed host and ASan/UBSan tests, guarding against same-named types across translation units causing ODR or destruction errors.

The iOS screen lives in `examples/ios/App.swift`; persistent UIKit rendering lives
in the platform library's `swift/NativeRenderer.swift`. The synchronous bridge and
debug/compatibility snapshot models remain in `swift/DocumentEngine.swift`.

`swift/A2UIDocumentEngine.swift` is the iOS A2UI entry point for hosts such as a chat cell. Its `applyMessage` method accepts one complete v0.9.1 message after the host has handled SSE/JSONL framing. It maps the generated document to `AsyncDocumentEngine`, using `updateData` when the template is unchanged, and exposes click-time action context for the host to authorize and deliver. It does not open a model connection or parse raw stream fragments. The standalone iOS demo screen still uses the DSL sample; the A2UI entry point is covered by XCTest.

`ImageLoader` is a Swift platform protocol in `swift/NativeImageView.swift`. A host supplies URL resolution, network/cache/decoding, and a cancellable load task. `NativeImageView` applies the resolved fit and accessibility description, cancels stale requests, and never asks C++ to fetch an image. The demo supplies a minimal HTTPS/bundle loader, not a production image cache.

`NativeCardView` owns Card's default rounded surface, outline, and shadow. Its
content is now a real child UIView with a parent-relative Yoga frame.

## Typed asynchronous rendering (2026-09-28)

`AsyncDocumentEngine()` defaults to ordered typed operations. Set `onBatch` before
loading and pass each batch to `NativeRenderer.apply`. The Apple C boundary uses
the same operation encoder as Android; it owns the encoded string for the callback
duration and Swift immediately decodes owning values. It does not encode a tree,
and the default path bypasses production DiffSnapshot. `RenderOperation.property`
distinguishes missing/removal from an explicit JSONValue.null.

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

`snapshotCompatibility: true` preserves old snapshot regression coverage.
A2UIDocumentEngine still explicitly uses that mode; its typed integration remains
pending. `DocumentEngine` retains synchronous snapshots for interop/debug tests.
Do not treat the default async migration as removal of every legacy path.

NativeRendererTests covers real Shell-to-UIKit hierarchy, relative frames, moves,
deletion/recreation, root replacement, events, stale View rejection, typed null
vs removal, custom creation, image lifetime and consumer-failure shutdown.
