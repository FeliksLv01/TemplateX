# Platform measurement and integration

## Synchronous C handle lifetime

Calls on one C engine/A2UI handle must be serialized by the host. The common C
boundary rejects same-handle reentry from synchronous callbacks with an error
literal, preserving the outer response/state. This includes host logging as well
as measurement. A different handle can be used independently.

Destroy during an active call is ignored: callers must retain the handle and
destroy it after the outer call returns. There is no deferred delete, extra
queue or cross-thread synchronization. A null handle can be destroyed; stale
handles and double destruction remain invalid. Swift's synchronous facade now
reuses these handles. WASM handles enforce equivalent active-call rules. JNI and
Apple asynchronous calls submit owning messages to Shell; escaping C++ failures
at entry are converted to platform errors. Engine/Layout Actor failures close
the mailbox and report on UI. This does not promise general OOM, native-signal,
Swift-trap or fatal-third-party recovery.

## Host logging

`common/templatex_logging.h` exposes `TemplateXSetLogCallback(context, callback,
release)` in the installed Core library. It uses the same process-wide sink as
C++ `SetLogFunction`, not a separate platform logging channel. Levels are warning
and error only. Register once at host initialization; a NULL callback disables
logging. No sink means no output. Operation errors remain separate from logs.

The callback receives borrowed UTF-8 bytes plus a length; copy them before
retaining. Calls are synchronous on the emitting thread and may be concurrent.
Neither callback may touch UI directly or block. Replacement does not wait for
in-flight calls; owned context survives until the final call finishes. The release
callback can run on the registration or emitting thread. Context ownership is
transferred even when registration fails; release runs exactly once when supplied.
Without release, the host must keep context valid until all calls finish.

Registration returns 1 on success and 0 on a caught C++ failure. A failed
registration leaves the previous sink in place. Host callbacks must not throw;
defensive C++ exception guards prevent a violating sink from breaking document
evaluation or permanently suppressing future logs. This does not catch native
signals, platform-language exceptions or fatal allocation failures.

Exception guards are enabled locally in boundary/dispatch implementation targets;
third-party exception policies remain unchanged. Android exposes `Runtime.setLogCallback` through
JNI with retained callback lifetime and UTF-8 byte-array transfer (see
`android/README.md`). Swift exposes `TemplateXLogging.setLogCallback` with a
nonthrowing `@Sendable` host closure (see `ios/README.md`). These are registration
bridges for the integrator's logger, not SDK-owned logging systems. Web exposes
`engine.setLogCallback` per TypeScript engine instance, with no
default console output (see `web/README.md`). Mobile Yoga configs forward warning
and error diagnostics through this same sink, with a `[Yoga]` prefix. Fatal
diagnostics map to error without changing Yoga's termination behavior. No host
sink means no output for these configured diagnostics. No-config Yoga global
diagnostics retain upstream behavior; the adapter does not modify global defaults.

## Measurement and rendering

Platform code belongs in the SDK, not the business demos:

- iOS: `ios/{api,renderer,components,views,generated}` contains the Swift sources for the TemplateX framework. Its root contains the Swift/C++ bridge.
- Android: `android/library/src/main/java/com/templatex/android/{api,renderer,components,views,generated}` uses one Kotlin package, `com.templatex.android`. Hosts use `TemplateView` or the lower-level `TemplateEngine`. JNI names target `com.templatex.android.TemplateEngine`, not MainActivity.
- Web: `web/index.ts` exports `TemplateView`, `TemplateEngine` and `DOMRenderer`. `template_engine.ts` manages the template instance and typed mutation commits. The demo's `templatex.ts` re-exports the package entry; per-node stores drive DOM/CSS Flexbox. The unused Yoga-backed Web path has been removed.

On both mobile platforms, `api/` contains host entry points, `renderer/` applies mutation batches, `components/` owns component behavior, `views/` draws native content, and `generated/` holds the typed catalog projections.

Mobile Text returns native typography measurements through Yoga's measure callback: Apple uses TextKit (`NSTextStorage`, `NSLayoutManager`, `NSTextContainer`) and Android uses StaticLayout. The current Web path lets browser DOM/CSS measure and draw text directly. The platforms do not share a cached layout artifact across phases.

The implementation refers to Lynx's `platform/darwin/ios/lynx/shadow_node/text/LynxTextShadowNode.m`, `LynxTextLayoutSpec.m`, `LynxTextLayoutManager.m`, and Android `behavior/shadow/text/TextShadowNode.java` and `TextRenderer.java` at the same commit. It implements only the current plain-text capability, not rich text, inline images, baseline alignment, or the full caching mechanism.

`fontSize`, `fontWeight` (400/700), and `maxLines` participate in style evaluation and snapshots; Text no longer defaults to a fixed height. Mobile measurement receives evaluated text/style and width/height constraints in Undefined, Exactly, or AtMost mode; Yoga applies final size constraints. A platform measurement failure returns non-finite dimensions so the core can report an error; exceptions cannot cross the ABI. The old synchronous Yoga Render path cannot size auto-height Text without a measurer. Web instead sends resolved styles and text to the DOM.

Android Runtime and its demo use Shell: load/updateData/dispatch/resize are queued, while onSnapshot/onError return through the UI Handler. Engine and layout share one background queue. NativeTextMeasurer stores only density/scaledDensity captured at creation, creates independent typography objects for each measurement, and does not retain Context or View. JNI obtains a thread-local JNIEnv through JavaVM; a global reference keeps the bridge alive until queue teardown. Close clears host callbacks but does not remove native teardown tasks already posted to Handler. Hosts must close on the main thread and recreate Runtime after configuration changes to refresh font metrics.

Image loading is platform-owned: iOS exposes `TemplateImageLoader`/`NativeImageView`, Android exposes `TemplateImageLoader`/`NativeImageView`, and Web uses the browser's native image loading. The host implements authorization and URL policy; the iOS demo uses SDWebImage, and the Android demo uses Glide for caching, decoding and cancellation. The mobile C++ runtime and Web TypeScript runtime resolve URL/fit/description and aspect ratio for their respective consumers; mobile maps sizing to Yoga and Web maps it to CSS. Image bytes never cross the engine bridge.

Card painting is also platform-owned (`NativeCardView` on iOS and Android, `card.css` on Web). Each runtime supplies the Card's single-child structure and padding. Mobile receives Yoga frames; Web renders the Card as a DOM parent with nested content and CSS layout.

Business components follow the same host boundary as Lynx native UI registration: Swift exposes `TemplateComponentRegistry.register(_:with:factory:)`, Kotlin exposes `runtime.components.register(manifest, factory)`, and Web exposes `ComponentRegistry.register(engine, manifest, renderer)`. The host registers the same component name and typed-prop manifest before `load`, then creates and updates its platform view from resolved snapshot `props`. Each registration belongs to one engine instance; it does not mutate a process-global catalog. The current demo renderers report an error when a non-structural node lacks a matching platform factory. This first slice has fixed/ratio sizing only; a custom view cannot yet send intrinsic size to Yoga or define custom actions.

Both mobile demos use `TemplateView`, backed by an internal `TemplateRender` and `TemplateEngine`. The Apple engine uses C++ Shell with a main-queue adapter; UIKit applies node-level deltas on display frames. The synchronous `TemplateSynchronousEngine` remains a Testing SPI for Swift/C++ regression tooling. C++ Actor lifetimes jointly retain the Swift bridge context to prevent a dangling measurement pointer after close. The current Web adapter evaluates the template input in TypeScript and coalesces mutation delivery into a microtask. Destruction cancels pending callbacks and releases the runtime state.

Mobile Shell reports each processed operation through a UI-queue callback separate from coalescible visual updates; inputs not processed before close are cancelled. Mobile UI commits coalesce on the platform display frame. The current Web adapter reports operation errors directly and coalesces visual tree commits in a microtask; browser font loading triggers native reflow. Font scaling, caching, and complex-text cross-platform visual regression remain open.
