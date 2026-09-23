# Apple integration

This directory provides Swift/C++ interoperability. `module.modulemap` imports `templatex_swift.h` as the `TemplateXCore` module. Xcode uses `SWIFT_OBJC_INTEROP_MODE = objcxx`, and the C++ standard matches the core at C++20. iOS has been verified; a native macOS renderer is not provided yet.

`templatex::Runtime` owns TemplateDocument through RAII without exposing Yoga or ANTLR types. Swift calls load/updateData/dispatch/render directly. Input and batched snapshots remain JSON; this path does not pass through a C ABI or Objective-C++. The returned `std::string` owns its data, which Swift immediately converts into its own String/Data. Copies of the facade share the same document, so calls must be serialized; the demo's `@MainActor DocumentEngine` enforces that requirement. The document runtime converts normal evaluation and validation failures into JSON errors, which Swift maps to Error. C++ exceptions must not cross the language boundary. This is not yet a full production RenderBatch interface and does not promise recovery from out-of-memory failures.

The internal layout coordinator is `templatex::LayoutRuntime`, distinct from the public Runtime. `testing/runtime_interop_test.cc` references both interfaces and checks type distinction, shared ownership, and destruction. It passed host and ASan/UBSan tests, guarding against same-named types across translation units causing ODR or destruction errors.

The iOS screen and UIKit renderer live in `examples/ios/App.swift`; the bridge and typed snapshot live in `platform/apple/swift/DocumentEngine.swift`. The common C ABI remains available to Android/JNI and Web/WASM.

`swift/A2UIDocumentEngine.swift` is the iOS A2UI entry point for hosts such as a chat cell. Its `applyMessage` method accepts one complete v0.9.1 message after the host has handled SSE/JSONL framing. It maps the generated document to `AsyncDocumentEngine`, using `updateData` when the template is unchanged, and exposes click-time action context for the host to authorize and deliver. It does not open a model connection or parse raw stream fragments. The standalone iOS demo screen still uses the DSL sample; the A2UI entry point is covered by XCTest.

`ImageLoader` is a Swift platform protocol in `swift/NativeImageView.swift`. A host supplies URL resolution, network/cache/decoding, and a cancellable load task. `NativeImageView` applies the resolved fit and accessibility description, cancels stale requests, and never asks C++ to fetch an image. The demo supplies a minimal HTTPS/bundle loader, not a production image cache.

`NativeCardView` owns Card's default rounded surface, outline, and shadow. The demo only positions it from the Yoga snapshot; Card's content remains a separate, already positioned child view in the current batched renderer.
