# Shell and execution queues

As of 2026-09-23, the mobile architecture follows Lynx-style Shell, Actor, TaskRunner, and UI-commit layering without a JS runtime or JS thread. Android and Apple demos use Shell's asynchronous snapshot commits. The current Web/Electron demo takes a separate no-Yoga resolved-tree path and does not link Shell.

## Ownership and execution order

UI calls Shell → Engine Actor serializes template, state, event, and expression work → a detached RenderTask captures evaluated data → Layout Actor runs platform measurement and Yoga when dirty → NativeFacade batches a node-level delta for the next platform frame.

Engine Actor exclusively owns TemplateDocument. Layout does not read mutable document state; RenderTask owns an independent component tree, properties, event handles, and revision. Platform renderers do not execute expressions. Event parameters read state when Engine processes that event, rather than being cached during rendering.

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
- The engine reevaluates only bindings whose expression reads intersect the data patch. A changed list `items` binding still rebuilds structure. Text and layout-style changes invalidate the layout version; unrelated changes reuse the previous Yoga frames.
- The UI queue coalesces internal full results, then derives `{delta,nodes,removed,order}` against the **last actually delivered frame**. This prevents skipped intermediate frames from losing changes. `request_id` rejects stale commits. `nodes` contains complete changed nodes, not individual property patches.
- Android uses Choreographer and Apple uses CADisplayLink for visual commits. The optional Yoga-backed Web path uses requestAnimationFrame; the current DOM path coalesces tree commits in a microtask and lets the browser schedule layout/paint. Priorities, delayed work, a retained Yoga tree, and scheduling traces are not implemented.
- Every processed operation gets an independent UI-queue `operation_result` callback (empty string on success), separate from coalescible render snapshots. The older `RenderCommit.operation_error` field remains for hosts without the new callback; all four demos use the independent result to avoid losing errors across consecutive operations. Inputs still waiting when the runtime closes are cancelled, so this is not a durable acknowledgement for out-of-process business actions.

## Verification

`testing/shell_test.cc` covers four strategies, snapshot isolation, unrelated-data layout reuse, ordered/coalesced frame commits, node deltas, close cancellation, and measurement-resource release on the owning queue. `testing/property_catalog_test.cc` covers typed property lookup, validation, Yoga projection, and failed-update rollback. iOS simulator XCTest, Android instrumentation and lint, Web Playwright, and Electron Playwright run against the shared demo. Physical-device performance and a retained Yoga tree remain unverified.
