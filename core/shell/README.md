# Shell and execution queues

As of 2026-09-28, the mobile architecture follows Lynx-style Shell, Actor, TaskRunner, PaintingContext and UI-commit layering without a JS runtime or JS thread. Shell delivers ordered typed batches to Renderer::Apply; diagnostic snapshots are opt-in. Android and Apple DSL/A2UI entries use NativeRenderer without snapshots. Web/Electron consume the same node operations without Yoga or Shell.

## Ownership and execution order

UI calls Shell → Engine Actor serializes template, state, event, and expression work → RenderTask captures owning node operations → Layout Actor applies them and runs platform measurement and Yoga when dirty → NativeFacade accumulates operations and changed relative frames for the next platform frame.

Engine Actor exclusively owns TemplateAssembler. Layout does not read mutable template input state; RenderTask owns typed property/structure/event operations, not a cloned Element tree. LayoutContext owns persistent local records and Yoga. The existing external data revision remains in compatibility JSON only; typed batches have no rendering revision. Platform renderers do not execute expressions. Event parameters read state when Engine processes that event, rather than being cached during rendering.

Actor implementation objects are created, used, and destroyed on their respective queues. Close immediately closes the mailbox, skips unexecuted operations, and enqueues destruction on the owning queue. In-flight layout may finish but must not call a closed host. The measurement-context release callback also runs on the layout queue, so the host must keep the UI message loop alive until teardown tasks drain.

| Strategy | UI | Engine | Layout |
|---|---|---|---|
| kAllOnUI | Main thread | Main thread | Main thread |
| kMostOnEngine | Main thread | Worker queue A | Worker queue A |
| kPartOnLayout | Main thread | Main thread | Worker queue A |
| kMultiThreads | Main thread | Worker queue A | Worker queue B |

Mobile hosts inject `TaskRunners{ui, worker, worker}` directly. Apple assigns each Shell to one of two shared GCD serial queues. Android uses one process-wide HandlerThread. Close invalidates only that Shell’s mailboxes and posts their destruction without draining or stopping the shared queue. The strategy factory and `CreateWorkerTaskRunner()` remain available for pure C++ hosts. Web/Electron do not instantiate Shell. The browser host still runs JavaScript, but the engine has no additional JS execution thread.

## Deliberate differences and boundaries

- Reference: local Lynx commit `60e55bc5873216ca602773d9d66c80380dc065a0`, especially `base/include/lynx_actor.h`, `core/base/threading/task_runner_manufactor.*`, `core/shell/README.md`, and `lynx_ui_operation_queue.h`. This is not a copy of the complete Lynx runtime.
- Lynx assigns shared runners in `core/base/threading/task_runner_manufactor.cc` and passes them to actors in `core/shell/lynx_shell.cc`. TemplateX uses platform queues for its combined Engine/Layout role so native measurement runs with GCD work-item autorelease semantics or on a JVM-attached Looper.
- Act always queues FIFO, even on the same thread, to avoid synchronous reentrancy. There is no ActSync, cross-queue blocking wait, or JS Actor.
- The engine reevaluates only bindings whose expression reads intersect the data patch. A changed list `items` binding still reevaluates a candidate structure. Text and layout-style changes invalidate layout; unrelated changes reuse previous Yoga frames. No layout version counter is used.
- The UI queue accumulates typed operations in order, including all intermediate create/delete/recreate and frame changes. Layout output uses parent-relative frames, followed by root size when changed. On layout failure, pending operations stay on the Layout runner until a successful layout. This is not renderer replay or acknowledgement.
- DiffSnapshot is removed. Optional diagnostic snapshots coalesce but never generate mutations. Existing `request_id` rejects duplicate/stale Shell submissions; it is not a new batch version.
- PaintingContext owns the platform Renderer on the UI runner. Apply success advances the queue's delivered request; failure closes the queue and reports an error. No replay or automatic remount is attempted. Hosts close/recreate the instance explicitly. Callback captures survive close from inside Apply.
- Android uses Choreographer for visual commits. On Apple, the UI queue coalesces ready commits in FIFO order and drains them before the main run loop sleeps, including during tracking. The native renderer borrows a batch of typed mutation and property records in one callback and copies them into owned Swift operations before invoking the host. The diagnostic snapshot and legacy JSON callback remain available. Lynx's `core/public/painting_ctx_platform_impl.h` also separates painting operations from platform delivery; TemplateX keeps the Apple flush asynchronous to avoid reentrant host calls. The DOM path accumulates operations in a microtask and lets the browser schedule layout/paint. Priorities, delayed work and scheduling traces are not implemented.
- On the first iOS asynchronous load, a root virtual list primes the same 16-item window that UIKit requests on mount. The engine transfers its cells with the root in one render task. Nested lists and reloads use their viewport callback. If speculative cell binding fails, the list still loads and the viewport request reports the binding error. Lynx's viewport-driven layout lives in `core/renderer/ui_component/list/list_layout_manager.cc`; this first-window hint uses the TemplateX coordinator's existing bound before a native viewport exists.
- Every processed operation gets an independent UI-queue `operation_result` callback (empty string on success), separate from coalescible render snapshots. The older `RenderCommit.operation_error` field remains for hosts without the new callback; all four demos use the independent result to avoid losing errors across consecutive operations. Inputs still waiting when the runtime closes are cancelled, so this is not a durable acknowledgement for out-of-process business actions.

## Verification

`testing/shell_test.cc` covers 50 live Shells sharing one worker, close during measurement and before initialization, continued rendering by the surviving Shell, all four strategies, owning task isolation, typed operation retention, sparse layout preparation, diagnostic snapshots, independent layout errors, close cancellation and owner-runner resource release. `testing/painting_queue_test.cc` checks relative frames, delete/recreate, measurement-failure retention, ordered frame accumulation, duplicate rejection, callback close, Actor failures and the actual Shell → PaintingContext → RecordingRenderer path. See IMPLEMENTATION.md for current platform verification; no physical-device performance claim is made.
