# Apple integration

This directory provides Swift/C++ interoperability. `module.modulemap` imports `templatex_swift.h` as the `TemplateXCore` module. Xcode uses `SWIFT_OBJC_INTEROP_MODE = objcxx`, and the C++ standard matches the core at C++20. iOS has been verified; a native macOS renderer is not provided yet.

`templatex::Runtime` owns Card through RAII without exposing Yoga or ANTLR types. Swift calls load/updateData/dispatch/render directly. Input and batched snapshots remain JSON; this path does not pass through a C ABI or Objective-C++. The returned `std::string` owns its data, which Swift immediately converts into its own String/Data. Copies of the facade share the same Card, so calls must be serialized; the demo's `@MainActor CardEngine` enforces that requirement. Card converts normal evaluation and validation failures into JSON errors, which Swift maps to Error. C++ exceptions must not cross the language boundary. This is not yet a full production RenderBatch interface and does not promise recovery from out-of-memory failures.

The internal layout coordinator is `templatex::LayoutRuntime`, distinct from the public Runtime. `testing/runtime_interop_test.cc` references both interfaces and checks type distinction, shared ownership, and destruction. It passed host and ASan/UBSan tests, guarding against same-named types across translation units causing ODR or destruction errors.

The iOS screen and UIKit renderer live in `examples/ios/App.swift`; the bridge and typed snapshot live in `examples/ios/CardEngine.swift`. The common C ABI remains available to Android/JNI and Web/WASM.
