# Platform measurement and integration

Platform code belongs in the SDK, not the business demos:

- Apple: `apple/swift` contains CardEngine, NativeTextLayout, and NativeTextView. The Xcode TemplateXApple static-library module is consumed by the demo; Swift calls the C++ Runtime directly.
- Android: `android/library` is an independent Android library with a Kotlin Runtime, NativeTextMeasurer, and NativeTextView. JNI names target `com.templatex.android.Runtime`, not MainActivity.
- Web/Electron: `web/runtime.ts` manages the WASM instance, measurement probe, and cleanup. The demo's `engine.ts` only re-exports it; the React page and whole-card renderer remain in the demo.

Text returns native typography measurements through Yoga's measure callback: Apple uses TextKit (`NSTextStorage`, `NSLayoutManager`, `NSTextContainer`), Android uses StaticLayout, and browsers use a hidden DOM element. Measurement and drawing use the same font, wrapping, and line-count settings. They follow the same typography path but do not yet share a cached layout artifact across phases.

The implementation refers to Lynx's `platform/darwin/ios/lynx/shadow_node/text/LynxTextShadowNode.m`, `LynxTextLayoutSpec.m`, `LynxTextLayoutManager.m`, and Android `behavior/shadow/text/TextShadowNode.java` and `TextRenderer.java` at the same commit. It implements only the current plain-text capability, not rich text, inline images, baseline alignment, or the full caching mechanism.

`fontSize`, `fontWeight` (400/700), and `maxLines` participate in style evaluation and snapshots; Text no longer defaults to a fixed height. Measurement receives evaluated text/style and width/height constraints in Undefined, Exactly, or AtMost mode. Yoga applies final size constraints. A platform measurement failure returns non-finite dimensions so the core can report an error; exceptions cannot cross the ABI. The old synchronous Render path cannot size auto-height Text without a measurer.

Android Runtime and its demo use Shell: load/updateData/dispatch/resize are queued, while onSnapshot/onError return through the UI Handler. Engine and layout share one background queue. NativeTextMeasurer stores only density/scaledDensity captured at creation, creates independent typography objects for each measurement, and does not retain Context or View. JNI obtains a thread-local JNIEnv through JavaVM; a global reference keeps the bridge alive until queue teardown. Close clears host callbacks but does not remove native teardown tasks already posted to Handler. Hosts must close on the main thread and recreate Runtime after configuration changes to refresh font metrics.

The Apple demo's AsyncCardEngine uses C++ Shell with a main-queue adapter; UIKit is updated after UI callbacks receive a full snapshot. The synchronous CardEngine remains for direct Swift/C++ calls and existing unit tests. C++ Actor lifetimes jointly retain the Swift bridge context to prevent a dangling measurement pointer after close. Web/Electron's `runtime.ts` uses WASM Shell's `kAllOnUI`; DOM probes measure on the main event loop. Destruction closes Shell before releasing JS callback slots and probes.

Shell reports each processed operation through a UI-queue callback separate from coalescible snapshots; inputs not processed before close are cancelled. UI commits currently coalesce by event-loop turn, not VSync. The Web demo handles font-loading invalidation by relayout; font scaling, caching, and complex-text cross-platform visual regression remain open.
