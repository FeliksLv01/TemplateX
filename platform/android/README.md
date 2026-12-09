# Android integration

This directory contains the JNI bridge and Android native renderer. JNI transfers state and render changes in batches per surface instead of making a cross-language call for every property.

## Application entry

```kotlin
val templateView = TemplateView(context, imageLoader)
container.addView(templateView, ViewGroup.LayoutParams(MATCH_PARENT, WRAP_CONTENT))
templateView.onRendered = { size -> /* Size in density-independent pixels. */ }
templateView.onError = { message -> /* Host error presentation. */ }
templateView.loadTemplate(templateJSON)
templateView.updateData(patchJSON)
// When permanently disposing the instance:
templateView.close()
```

`TemplateView` uses its measured content width, handles pixel/dp conversion, and measures wrap-content height from committed Core layout. A template loaded before positive width waits for measurement/layout; subsequent patches retain order. Byte-array input is copied at submission. Width changes resize the existing engine. The existing Core viewport range remains 160–4096 dp; a positive width outside that range reports a Core validation error. Detaching/reparenting does not close the instance or reset its state. The host must call `close()` on permanent disposal (for example Activity `onDestroy` or a released reusable host); Android garbage collection is not a native-resource teardown contract. Close is terminal and cancels images and pending inputs. All view/engine operations run on the main thread.

Register custom components through `registerComponent` or typed `registerCatalogComponent` before loading. `viewForId` exposes a native node for specialized host integration; `resolvedNode` is diagnostic. `TemplateEngine`, `NativeRenderer` and `TemplateComponentRegistry` remain lower-level APIs. Their filenames match their class names. `TemplateA2UIEngine` is a separate optional protocol adapter. There are no aliases for the previous `Runtime` / `A2UIRuntime` names: rebuild JNI and update imports, callback wiring and consumer rules together.

JNI exports target `com.templatex.android.TemplateEngine`; `consumer-rules.pro` preserves native entry points, private callbacks and its `LogSink`. The public view does not introduce a second scheduling layer: Shell posts Engine and Layout work to one process-wide `HandlerThread("TemplateX-Engine")` at display priority. JNI caches the Handler posting method and checks the worker Looper for queue identity. The worker enters native code already attached to the JVM. Each accepted Runnable owns one native task until execution, including actor teardown after view close. The main Handler and Choreographer deliver UI callbacks and frame batches.

Lynx source correspondence: `platform/android/lynx_android/src/main/java/com/lynx/tasm/LynxView.java` owns `LynxTemplateRender`, which routes loading/data/lifecycle work to its native runtime. TemplateX follows that ownership boundary while retaining JSON templates, its existing C++ Shell and typed native mutations; it does not add Lynx JavaScript dependencies.

Host entry points in `api/` use the Template prefix. Renderer, component, view and generated types use names such as `NativeRenderer`, `ListComponent` and `GeneratedNodeProperties`. JNI binds to `TemplateEngine` and its nested `LogSink`. See [the platform API matrix](../../docs/public-api.md).

## Validation (2026-10-27)

- arm64-v8a JNI, Debug application/test APKs, Release AAR, application lint and library lint passed.
- API 35 arm64 emulator: all 51 instrumentation tests passed, including six TemplateView tests for load/update/events/resize/wrap-content measurement, deferred width and ordered patches, copied input, custom component identity across reparenting, terminal close, late images and consumer-failure cleanup. Existing A2UI, logger, renderer, theme and real application List/Scroll regressions also passed.
- Release AAR contains the new class names and updated consumer rules; all 15 exported JNI entry points use TemplateEngine, with no previous Runtime exports.
- A separately built R8-minified Release Demo installed and cold-launched on the same emulator. Actual clicks updated template state and switched to the dark theme while retaining that state. R8 mapping preserves the JNI class and private callbacks. This is a minified application smoke check, separate from the complete Debug instrumentation suite.

Physical-device runs, API 26 execution and performance comparisons were not part of this change.

## Host logging

Register a process-wide host callback with `TemplateLogging.setLogCallback` before
loading templates. It returns false on native registration failure, leaving the
previous callback active. JVM allocation/linkage exceptions can still propagate
during registration. Pass null to disable; closing an individual TemplateEngine does
not clear the shared logger.

```kotlin
TemplateLogging.setLogCallback { level, message ->
    when (level) {
        TemplateLogLevel.WARNING -> android.util.Log.w("TemplateX", message)
        TemplateLogLevel.ERROR -> android.util.Log.e("TemplateX", message)
    }
}
```

Logcat here is the host's choice, not SDK default output. The callback receives
an owned UTF-8-decoded String on the emitting thread, potentially concurrently;
it must be prompt, thread-safe and must not touch UI directly. Avoid capturing
Activities or Views in this process-wide callback. JNI retains the callback with
a global reference until replacement/unregistration and all in-flight calls
finish. Reentrant unregister is supported. The boundary clears Java exceptions
raised by logging callbacks so they cannot poison later JNI work; it does not
recover process crashes or replace TemplateEngine.onError. Consumer shrinker rules
preserve the native callback entry. TemplateX-owned Yoga configs forward their
warning/error diagnostics through the same callback with a `[Yoga]` prefix.

## Incremental path (2026-09-28)

`TemplateEngine(context)` defaults to typed operations. Set `onBatch` before loading and
pass each received array to `NativeRenderer.apply` on the UI thread. Core retains
typed values through the UI queue. JNI sends ordered operations as one little-endian direct byte buffer. Successful renders do not generate tree snapshots or
call DiffSnapshot. The existing request sequence remains a Shell ordering guard,
not a rendering revision or acknowledgement.

NativeRenderer owns native nodes, property/style records and actual parent-child
ViewGroups. Moves detach/reinsert existing Views; explicit deletion releases
images and removes their records. Frame operations use parent-relative positions.
Container Views no longer flatten into the demo's host. Root-size operations
update the host height. Component factories receive initialized props at creation,
followed by resolved updates after the batch. Image loading remains host-injected.

The Demo uses `TemplateView` and injects its image loader. The internal `TemplateRender` owns one engine and renderer, applies batches, and forwards render sizes and errors. `resolvedNode` remains an opt-in per-node diagnostic copy. Consumer exceptions close the engine and renderer rather than applying dependent deltas to partially updated views.

`debugSnapshots = true` is an explicit diagnostic path for the preexisting
snapshot regression tests. Apple and Web also consume typed mutations; Web uses
CSS layout rather than Yoga frames.
`onSnapshot` is used only in debug mode. Do not subscribe to it on the
default typed runtime.

NativeRendererTest covers the real JNI path, hierarchy, identity after reorder,
deletion/recreation, root replacement, current events, custom null vs removal and
image request lifetime. TemplateEngineTest preserves the previous snapshot coverage.

## A2UI entry

`TemplateA2UIEngine(context)` accepts complete supported v0.9.1 messages after host stream
framing. It shares the C processor with Apple, then loads/updates the ordinary
typed TemplateEngine. Its `onBatch(runtime, batch)` supplies the active runtime so the
host can create a NativeRenderer for that Surface; pass `onAction = entry::dispatch`
to the renderer. The processor evaluates action context at click time and
`onAction` supplies the encoded client action for host authorization/transport.

Close the current NativeRenderer on `onDeleted`; a subsequent Surface gets a new
TemplateEngine and full initial mount. reset/close cancel queued work before releasing
the old Surface. Consumer failure closes both entries. The standalone screen
still uses the DSL sample; A2UIEngineTest exercises JNI, NativeRenderer reuse,
current action context, invalid input, delete/recreate/reset and callback failure.

## Android V2 rendering and prefetch

The JNI buffer is borrowed for one synchronous callback. TemplateView reads the nine
mutation kinds directly. The public engine observer receives an owning JSONArray
assembled from those same fields. Both paths preserve explicit null separately
from property removal. Text measurement accepts typed UTF-8 text and font
metrics. A synchronized 512-entry LRU holds layout and intrinsic dimensions.
Cache keys include constraint mode, pixel width and paint attributes, including
color because StaticLayout retains its paint. NativeTextView draws the layout
with the node's border and padding offsets.

Each renderer retains at most 32 detached views per supported component type
(View, Row, Column, Text, Image and Card). A view returned through public
`viewForId` remains exclusive to that node, so references held by the host cannot
later act on another node. Closing a renderer discards its pool.

```kotlin
TemplatePrefetcher.prefetch("detail", txbBytes, dataJson, widthDp) {
    view.loadBinaryTemplate(txbBytes, dataJson, "detail")
}
```

Use the same key, input, width and theme for preparation and loading. JSON uses
`prefetch(key, json, width)` and `loadTemplate(json, prefetchKey)`. Cancellation,
batch limits and density fallback are described in the [public API](../../docs/public-api.md).

The Lynx reference path is `core/renderer/dom/element.cc` (style updates),
`core/renderer/ui_wrapper/layout/layout_node.cc` (dirty layout),
`core/renderer/ui_wrapper/painting/android/painting_context_android.cc` and
`platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/PaintingContext.java`
(UI operations). Its `shadow/TextLayout.java` and `ui/text/UIText.java` separate
layout from drawing. TemplateX encodes its closed JSON mutation vocabulary and
uses Yoga frames, with intrinsic measurement on the layout runner.

## Host actions

`TemplateView` and `TemplateEngine` expose `onAction` and `registerActionHandler(type, handler)` on the main thread. Each `TemplateActionEvent` contains `type`, `paramsJSON`, `targetID` and `eventType`. Registration replaces the previous handler for that name. Closing the engine releases all handlers. A bound view consumes its long click and dispatches once.

```kotlin
view.registerActionHandler("track") { event ->
    analytics.record(event.type, event.paramsJSON)
}
```

See the [event syntax and dispatch order](../../docs/public-api.md#native-template-events-and-host-actions).
