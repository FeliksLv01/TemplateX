# Native initial mount latency — 2026-10-09

After the AST theme benchmark showed 31.7/27.9 ms native UI readiness for a small View, the complete async path was traced. Engine parsing/evaluation and native text measurement/Yoga finish before `UIOperationQueue` receives the first batch. The queue nevertheless scheduled that completed batch through the host frame callback (iOS CADisplayLink, Android Choreographer).

## Change and reference

In `core/shell/ui_operation_queue.h`, the first pending commit now posts a normal asynchronous UI task rather than requesting an animation frame. The existing queue still merges all pending operations FIFO until that task executes. Once the first commit succeeds, later updates continue using frame batching. Stale/duplicate IDs, terminal renderer failure, callback reentry and close cancellation remain enforced. Load remains asynchronous, and parsing/text measurement/Yoga stay on the existing worker path. No callback transport, platform renderer, template syntax, or Web/Electron runtime changed.

Lynx reference: `core/shell/lynx_ui_operation_async_queue.cc::FlushOnTASMThread` posts a completed-operation flush to the UI runner. TemplateX keeps its smaller Actor pipeline and does not import Lynx condition-variable/UI-thread waits. See [the full traced path](../lynx-layering-audit.md#2026-10-09-initial-native-commit-scheduling).

## Same View and same timing boundary

19 nodes, 48 theme occurrences, 21 distinct theme expressions, Hi dark/125%, width 390. The benchmark sources and timer boundaries were unchanged: new async engine/renderer creation and Load through native batch application and forced host layout. Ten warmups are discarded and 60 samples retained per UI case, alternating expression/literal order. Updated Release Core/SDK/JNI with Debug native harnesses; all builds and functional suites finished before sequential Android/iOS timing runs.

| UI readiness (ms) | Before P50 | After P50 | Before P95 | After P95 |
|---|---:|---:|---:|---:|
| ios | 31.730 | 4.361 | 33.836 | 6.547 |
| android | 27.922 | 9.464 | 39.961 | 24.426 |

| After metric (ms, P50 / P95) | iOS | Android |
|---|---:|---:|
| `ready_literal` | 4.258 / 9.638 | 6.944 / 27.634 |
| `apply_layout_expression` | 2.622 / 3.239 | 4.066 / 14.126 |
| `ready_color` | 16.465 / 16.859 | 16.230 / 18.162 |
| `ready_font` | 16.434 / 16.967 | 16.425 / 21.072 |

The large readiness reduction is consistent with removing the known initial frame wait. Smaller changes in component application and synchronous loading also occurred, including the literal control, so do not attribute every difference to this one branch or claim a fixed speedup ratio. Later theme updates remain around 16.4 ms in these native runs because they intentionally keep frame batching. Android P95 readiness is still 24.4 ms; this change does not establish that every mount fits inside one 60 Hz frame. Further tail work requires profiling on the production/physical-device configuration, rather than changing timing boundaries.

Native containers are real but detached UIKit/Android view hierarchies. Readiness is property application plus forced layout, not GPU/compositor/physical display presentation. These are warm-process simulator/emulator observations, excluding cold app startup, network and fixture I/O. Web was unchanged and not rerun; the previous 1.7 ms median is a reference from the AST report, not a new measurement.

## Verification

- Core host 21/21 and ASan/UBSan 20/20 passed. Queue/Shell tests now explicitly require asynchronous initial delivery without a frame callback, pending initial FIFO merging, subsequent frame batching/coalescing, duplicate rejection, close-before-initial cancellation, reentry, terminal renderer errors, self-close capture lifetime and all thread strategies. Two preexisting assertions that required a first-frame callback were updated to the new scheduling policy; the complete suites were rerun.
- iOS device/simulator Release SDK archives and textual-interface validation passed. Native XCTest 38/38 passed, excluding the benchmark. Isolated benchmark passed in 3.567 seconds.
- Android Release Core/JNI and Debug APK/instrumentation builds passed. Full non-benchmark regression 37/37 passed, including real horizontal image-list gestures/return, reuse, state, errors, theme and lifecycle cases. Isolated benchmark passed in 4.909 seconds.
- The first commit still applies the existing typed batch on the UI thread. No synchronous entry point or extra per-property bridge call was added.

Raw local evidence: `out/first-mount-{host,sanitize}-test.log`, `out/first-mount-ios-tests.log`, `out/first-mount-android-tests.log`, `out/theme-benchmark-ios-first-mount.log`, `out/theme-benchmark-android-first-mount.log`, `out/theme-benchmark-android-metrics-first-mount.log`, and `out/theme-benchmark-{ios,android}-first-mount.json`. Benchmark xcresult: `out/theme-benchmark-ios/Logs/Test/Test-TemplateXDemo-2026.10.09_21-28-53-+0800.xcresult`. [Current machine-readable results and source hashes](2026-10-09-initial-mount.json); [before results](2026-10-09-theme-ast.md).

Environment remains Apple M5 Pro host, iPhone 18 Pro/iOS 27.0 arm64 simulator, Android 15/API35 arm64 emulator. This native-only change was not committed or deployed to Cowork.
