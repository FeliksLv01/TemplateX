# Shell and execution queues

As of 2026-09-28, the mobile architecture follows Lynx-style Shell, Actor, TaskRunner, and UI-commit layering without a JS runtime or JS thread. Shell delivers ordered typed batches with optional compatibility snapshots. Android Runtime and Apple AsyncDocumentEngine default to NativeRenderer consumption without snapshots. Apple A2UI still explicitly uses compatibility output. The current Web/Electron demo takes a separate no-Yoga resolved-tree path and does not link Shell.

## Ownership and execution order

UI calls Shell → Engine Actor serializes template, state, event, and expression work → RenderTask captures owning node operations → Layout Actor applies them and runs platform measurement and Yoga when dirty → NativeFacade accumulates operations and changed relative frames for the next platform frame.

Engine Actor exclusively owns TemplateDocument. Layout does not read mutable document state; RenderTask owns typed property/structure/event operations, not a cloned Element tree. LayoutContext owns persistent local records and Yoga. The existing external data revision remains in compatibility JSON only; typed batches have no rendering revision. Platform renderers do not execute expressions. Event parameters read state when Engine processes that event, rather than being cached during rendering.

Actor implementation objects are created, used, and destroyed on their respective queues. Close immediately closes the mailbox, skips unexecuted operations, and enqueues destruction on the owning queue. In-flight layout may finish but must not call a closed host. The measurement-context release callback also runs on the layout queue, so the host must keep the UI message loop alive until teardown tasks drain.

| Strategy | UI | Engine | Layout |
|---|---|---|---|
| kAllOnUI | Main thread | Main thread | Main thread |
| kMostOnEngine | Main thread | Worker queue A | Worker queue A |
| kPartOnLayout | Main thread | Main thread | Worker queue A |
| kMultiThreads | Main thread | Worker queue A | Worker queue B |

Queues need not map one-to-one to physical threads. Android and Apple demos use `kMostOnEngine`, sharing a background worker for engine and layout. The optional Yoga-backed WASM path uses `kAllOnUI`; the current no-Yoga Web/Electron path does not instantiate Shell. The browser host still runs JavaScript, but the engine has no additional JS execution thread.

## Deliberate differences and boundaries

- Reference: local Lynx commit `60e55bc5873216ca602773d9d66c80380dc065a0`, especially `base/include/lynx_actor.h`, `core/base/threading/task_runner_manufactor.*`, `core/shell/README.md`, and `lynx_ui_operation_queue.h`. This is not a copy of the complete Lynx runtime.
- Act always queues FIFO, even on the same thread, to avoid synchronous reentrancy. There is no ActSync, cross-queue blocking wait, or JS Actor.
- The engine reevaluates only bindings whose expression reads intersect the data patch. A changed list `items` binding still reevaluates a candidate structure. Text and layout-style changes invalidate layout; unrelated changes reuse previous Yoga frames. No layout version counter is used.
- The UI queue accumulates typed operations in order, including all intermediate create/delete/recreate and frame changes. Layout output uses parent-relative frames, followed by root size when changed. On layout failure, pending operations stay on the Layout runner until a successful layout. This is not renderer replay or acknowledgement.
- Compatibility snapshots alone still coalesce and derive `{delta,nodes,removed,order}` against the last delivered snapshot using DiffSnapshot. Both default mobile typed paths disable snapshot encoding and skip this diff; Apple A2UI and explicit compatibility tests retain it. Existing `request_id` rejects duplicate/stale Shell submissions; it is not a new batch version.
- Android uses Choreographer and Apple uses CADisplayLink for visual commits. The optional Yoga-backed Web path uses requestAnimationFrame; the current DOM path coalesces tree commits in a microtask and lets the browser schedule layout/paint. Priorities, delayed work and scheduling traces are not implemented. Persistent mobile Yoga nodes are implemented.
- Every processed operation gets an independent UI-queue `operation_result` callback (empty string on success), separate from coalescible render snapshots. The older `RenderCommit.operation_error` field remains for hosts without the new callback; all four demos use the independent result to avoid losing errors across consecutive operations. Inputs still waiting when the runtime closes are cancelled, so this is not a durable acknowledgement for out-of-process business actions.

## Verification

`testing/shell_test.cc` covers all four strategies, owning task isolation, typed operation retention, layout reuse, compatibility deltas, close cancellation and owner-runner measurement-resource release. `testing/painting_queue_test.cc` checks relative frames, unchanged-child frame suppression, delete/recreate, measurement-failure retention, ordered frame accumulation, duplicate rejection, reentrant submission and the real Shell callback path through RecordingRenderer. Platform interaction and physical-device performance were not rerun for this batch.
