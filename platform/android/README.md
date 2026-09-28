# Android integration

This directory contains the JNI bridge and Android native renderer. JNI transfers state and render changes in batches per surface instead of making a cross-language call for every property.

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

`snapshotCompatibility = true` is a temporary explicit path for the preexisting
snapshot regression tests. Apple remains on that old Core output path and Web
still uses its existing resolved-tree/CSS path; neither migration is claimed done.
`onSnapshot` is used only in compatibility mode. Do not subscribe to it on the
default typed runtime.

NativeRendererTest covers the real JNI path, hierarchy, identity after reorder,
deletion/recreation, root replacement, current events, custom null vs removal and
image request lifetime. RuntimeTest preserves the previous snapshot coverage.
