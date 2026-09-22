# Shell and execution queues

As of 2026-09-23, the architecture follows Lynx-style Shell, Actor, TaskRunner, and UI-commit layering without a JS runtime or JS thread. Android, Apple, Web, and Electron demos use Shell's asynchronous snapshot commits.

## Ownership and execution order

UI calls Shell → Engine Actor serializes template, state, event, and expression work → a detached RenderTask captures evaluated data → Layout Actor runs platform measurement and Yoga → NativeFacade commits a complete snapshot on the UI queue.

Engine Actor exclusively owns Card. Layout does not read mutable Card state; RenderTask owns an independent component tree, properties, event handles, and revision. Platform renderers do not execute expressions. Event parameters read state when Engine processes that event, rather than being cached during rendering.

Actor implementation objects are created, used, and destroyed on their respective queues. Close immediately closes the mailbox, skips unexecuted operations, and enqueues destruction on the owning queue. In-flight layout may finish but must not call a closed host. The measurement-context release callback also runs on the layout queue, so the host must keep the UI message loop alive until teardown tasks drain.

| Strategy | UI | Engine | Layout |
|---|---|---|---|
| kAllOnUI | Main thread | Main thread | Main thread |
| kMostOnEngine | Main thread | Worker queue A | Worker queue A |
| kPartOnLayout | Main thread | Main thread | Worker queue A |
| kMultiThreads | Main thread | Worker queue A | Worker queue B |

Queues need not map one-to-one to physical threads. Android and Apple demos use `kMostOnEngine`, sharing a background worker for engine and layout. WASM uses `kAllOnUI`; work is queued asynchronously on the browser event loop without pthreads or a Worker. Other requested WASM strategies return invalid TaskRunners, which callers must check with `valid()`. The browser host still runs JavaScript, but the engine has no additional JS execution thread.

## Deliberate differences and boundaries

- Reference: local Lynx commit `60e55bc5873216ca602773d9d66c80380dc065a0`, especially `base/include/lynx_actor.h`, `core/base/threading/task_runner_manufactor.*`, `core/shell/README.md`, and `lynx_ui_operation_queue.h`. This is not a copy of the complete Lynx runtime.
- Act always queues FIFO, even on the same thread, to avoid synchronous reentrancy. There is no ActSync, cross-queue blocking wait, or JS Actor.
- The UI queue coalesces pending complete snapshots, not accepted engine-side state operations or events. `request_id` prevents an older commit from overwriting a newer one.
- Coalescing is currently at event-loop-turn granularity, not VSync. Priority, delayed tasks, incremental UI instructions, and scheduling traces are not implemented.
- Android uses Handler, Apple uses `dispatch_get_main_queue`, and Web/Electron use an Emscripten event-loop adapter. UIKit views and DOM are accessed only on the UI queue; Apple background measurement creates independent TextKit objects for each request.
- Every processed operation gets an independent UI-queue `operation_result` callback (empty string on success), separate from coalescible render snapshots. The older `RenderCommit.operation_error` field remains for hosts without the new callback; all four demos use the independent result to avoid losing errors across consecutive operations. Inputs still waiting when the runtime closes are cancelled, so this is not a durable acknowledgement for out-of-process business actions.

## Verification

`testing/shell_test.cc` covers four strategies, snapshot isolation and repeatable layout, ordered/coalesced commits, error state, close cancellation, close before initialization, and measurement-resource release on the owning queue. Host and ASan/UBSan tests passed. Platform thread-affinity behavior requires separate verification after each asynchronous integration.
