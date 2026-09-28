# Android integration

This directory contains the JNI bridge and Android native renderer. JNI transfers state and render changes in batches per surface instead of making a cross-language call for every property.

## Host logging

Register a process-wide host callback with `Runtime.setLogCallback` before
loading documents. It returns false on native registration failure, leaving the
previous callback active. JVM allocation/linkage exceptions can still propagate
during registration. Pass null to disable; closing an individual Runtime does
not clear the shared logger.

```kotlin
Runtime.setLogCallback { level, message ->
    when (level) {
        Runtime.LogLevel.WARNING -> android.util.Log.w("TemplateX", message)
        Runtime.LogLevel.ERROR -> android.util.Log.e("TemplateX", message)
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
recover process crashes or replace Runtime.onError. Consumer shrinker rules
preserve the native callback entry. TemplateX-owned Yoga configs forward their
warning/error diagnostics through the same callback with a `[Yoga]` prefix.

## Incremental path (2026-09-28)

`Runtime(context)` defaults to typed operations. Set `onBatch` before loading and
pass each received array to `NativeRenderer.apply` on the UI thread. Core retains
typed values through the UI queue; `platform/common/render_batch.cc` encodes only
ordered operations at JNI. Successful renders do not generate tree snapshots or
call DiffSnapshot. The existing request sequence remains a Shell ordering guard,
not a rendering revision or acknowledgement.

NativeRenderer owns native nodes, property/style records and actual parent-child
ViewGroups. Moves detach/reinsert existing Views; explicit deletion releases
images and removes their records. Frame operations use parent-relative positions.
Container Views no longer flatten into the demo's host. Root-size operations
update the host height. Component factories receive initialized props at creation,
followed by resolved updates after the batch. Image loading remains host-injected.

The Demo only creates the runtime/renderer, provides image loading, loads inputs
and displays diagnostics. `resolvedNode` is a per-node diagnostic copy, not input
to rendering or a second full tree. On a platform callback/factory exception,
Runtime closes the stream and reports the error; dependent deltas are not applied
to partially updated Views. No automatic remount or retry protocol is added.
The host must close both Runtime and NativeRenderer during teardown.

`debugSnapshots = true` is an explicit diagnostic path for the preexisting
snapshot regression tests. Apple and Web also consume typed mutations; Web uses
CSS layout rather than Yoga frames.
`onSnapshot` is used only in debug mode. Do not subscribe to it on the
default typed runtime.

NativeRendererTest covers the real JNI path, hierarchy, identity after reorder,
deletion/recreation, root replacement, current events, custom null vs removal and
image request lifetime. RuntimeTest preserves the previous snapshot coverage.

## A2UI entry

`A2UIRuntime(context)` accepts complete supported v0.9.1 messages after host stream
framing. It shares the C processor with Apple, then loads/updates the ordinary
typed Runtime. Its `onBatch(runtime, batch)` supplies the active runtime so the
host can create a NativeRenderer for that Surface; pass `onAction = entry::dispatch`
to the renderer. The processor evaluates action context at click time and
`onAction` supplies the encoded client action for host authorization/transport.

Close the current NativeRenderer on `onDeleted`; a subsequent Surface gets a new
Runtime and full initial mount. reset/close cancel queued work before releasing
the old Surface. Consumer failure closes both entries. The standalone screen
still uses the DSL sample; A2UIRuntimeTest exercises JNI, NativeRenderer reuse,
current action context, invalid input, delete/recreate/reset and callback failure.
