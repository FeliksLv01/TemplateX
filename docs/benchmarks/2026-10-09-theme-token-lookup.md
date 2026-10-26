# Field-aware theme token lookup — 2026-10-09

Working base: `6b64c72`, uncommitted Core/TS optimization. Uses the same 19-node View, 48 theme references, 21 unique expressions, dark Example theme at 125%, width 390, 10 warmups and 60 UI samples as the [baseline](2026-10-09-theme-view.md). Android Core uses 50 warmups and 500 samples. Release Core/SDK/JNI rebuilt before capture; native harnesses remain Debug. Runs were sequenced after all builds completed.

Only known color/font style fields bypass general context validation and AST execution for canonical pure references. Initial expression compilation remains enabled, so malformed syntax and cache-budget rules are unchanged. The isolated compile/evaluate microbenchmarks explicitly call the general expression API; they do **not** measure the new property lookup path.

## Observations

| Metric (ms, P50 / P95) | Before | After |
|---|---:|---:|
| web `load_expression` | 2.700 / 3.300 | 0.400 / 0.700 |
| web `load_literal` | 0.100 / 0.200 | 0.200 / 0.300 |
| web `ready_expression` | 3.600 / 4.200 | 1.600 / 2.800 |
| web `ready_color` | 2.200 / 3.200 | 0.700 / 1.500 |
| web `ready_font` | 2.800 / 4.500 | 1.200 / 1.800 |
| ios `load_expression` | 0.361 / 0.400 | 0.293 / 0.311 |
| ios `load_literal` | 0.169 / 0.209 | 0.175 / 0.218 |
| ios `ready_expression` | 31.578 / 33.001 | 31.789 / 37.214 |
| ios `ready_color` | 16.612 / 17.728 | 16.308 / 17.387 |
| ios `ready_font` | 16.276 / 17.950 | 16.463 / 23.234 |
| android-core `load_expression` | 1.144 / 2.918 | 0.462 / 1.038 |
| android-core `load_literal` | 0.319 / 1.053 | 0.157 / 0.383 |
| android `ready_expression` | 27.574 / 55.351 | 22.218 / 62.867 |
| android `ready_color` | 16.494 / 19.162 | 16.245 / 19.353 |
| android `ready_font` | 16.365 / 21.733 | 16.364 / 21.645 |

Web loading falls from 2.7 to 0.4 ms median; iOS synchronous initialization from 0.361 to 0.293 ms. Android Core initialization falls from 1.144 to 0.462 ms, but its literal control also falls from 0.319 to 0.157 ms and unrelated general-expression microbenchmarks speed up. That environmental drift prevents attributing the entire Android difference to this change. These are sequential session observations rather than randomized same-binary A/B or physical-device guarantees.

Native UI-ready time is dominated by existing engine/main-thread/frame scheduling and host layout; it remains around 32 ms for new iOS instances and 16 ms for native theme refresh. The lookup optimization does not eliminate these costs. Native containers are detached real UIKit/Android views with forced layout; no GPU/compositor/display presentation is measured. Web forces DOM layout, also without presentation timing. All baseline environment and scope limitations still apply.

## Verification and evidence

- Core host: 21/21 and ASan/UBSan 20/20 tests passed; added mixed text/layout/conditional color, scalar borderColor and composite-wrapper coverage. Existing tests verify missing-token rollback, state/identity retention, no-op snapshots, paint-only color, font remeasurement and List windows.
- Web production build and full browser regression passed. Instrumented general evaluator calls prove a pure color reference in text still evaluates normally while the same source in color/borderColor bypasses it; fontSize bypasses while width remains general. Independent playground test/lint/build passed with the rebuilt vendor package.
- iOS device/simulator SDK archive and textual-interface validation passed; benchmark XCTest passed on iPhone 18 Pro / iOS 27.0 simulator.
- Android Release JNI/Core and Debug APK/instrumentation builds passed; benchmark test passed on Android 15 API 35 arm64 emulator.
- Raw captures: `out/theme-benchmark-ios-optimized.log`, its xcresult, `out/theme-benchmark-android-optimized.log`, `out/theme-benchmark-android-metrics-optimized.log`, and `out/theme-benchmark-{ios,android,android-core,web}-optimized.json`.
- [Machine-readable after results](2026-10-09-theme-token-lookup.json); baseline files are preserved unchanged.

Implementation and Lynx reference paths are documented in [theme design](../theme-design.md#field-aware-token-lookup-2026-10-09). No public token syntax, native transport or platform renderer implementation changed.

Cowork playground vendor package rebuilt and deployed to original work `774349`, version `4.0.2`. Online reload loaded `index-CT5iHdH4.js`; click state survived dark theme and 125% font toggles. Screenshot: `out/evidence/cowork-theme-token-lookup.jpg`.

## Subsequent AST recognition change

The recorded measurements above were captured **before** the string recognizer was replaced with AST metadata. Current Core/TS now extract non-optional static string-key member paths from the existing compiled AST. This follow-up has passed host 21/21, ASan/UBSan 20/20, Web full regression/build, iOS SDK device/simulator archive/interface checks, Android Release JNI/Core and APK/instrumentation builds, and playground test/lint/build. It has not been separately benchmarked; do not attribute the earlier timing deltas to regex removal. Cowork work 774349 is now version 4.0.3; online reload of index-uXbZxwWJ.js and dark/125% toggles verified retained click state. Evidence: out/evidence/cowork-theme-ast.jpg.

The subsequent AST version has now been measured separately: [AST benchmark results](2026-10-09-theme-ast.md). Earlier measurements above remain unchanged.
