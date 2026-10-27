# Example theme view benchmark — 2026-10-09

The owner requested measurements before deciding on a direct-token lookup optimization. **No theme evaluator/runtime code was changed.** The existing `${theme.color.*}` / `${theme.font.*.*}` implementation is measured. The prior, unrelated public Web package export remains a working-tree change. No Git commit or Cowork deployment was made for this benchmark.

The shared `examples/shared/theme.json` contains 19 nodes, 48 theme references and 21 distinct theme expressions. Initial configuration matches the supplied screenshot: Example dark, 125% typography, width 390 logical units. The constant control replaces only theme references with the same resolved values; business data/event expressions remain. Native JSON inputs are compacted before timing; fixture I/O and control construction are excluded.

## Results

All values below are milliseconds, **P50 / P95**. UI paths use 10 warmup iterations and 60 recorded samples. New-view expression/constant runs alternate order. Android Core uses 50 warmup iterations and 500 recorded samples.

| Operation | iOS | Android | Web |
| --- | ---: | ---: | ---: |
| New expression view: request to UI ready | 31.58 / 33.00 | 27.57 / 55.35 | 3.60 / 4.20 |
| New constant view: request to UI ready | 31.87 / 33.67 | 26.90 / 62.32 | 1.10 / 1.30 |
| New expression view: UI apply + host layout | 3.37 / 4.73 | 6.98 / 25.86 | 0.80 / 1.00 |
| Color toggle: request to UI ready | 16.61 / 17.73 | 16.49 / 19.16 | 2.20 / 3.20 |
| Font toggle: request to UI ready | 16.28 / 17.95 | 16.36 / 21.73 | 2.80 / 4.50 |

Native request-to-ready includes worker/main-thread queues and frame batching. The medians near 16 ms and 32 ms must not be attributed to expression evaluation. The Android emulator's new-view tail varies substantially; its constant control is also variable.

| Document initialization, excluding UI and layout | iOS sync API | Android Core executable | Web template runtime |
| --- | ---: | ---: | ---: |
| With theme expressions | 0.361 / 0.400 | 1.144 / 2.918 | 2.700 / 3.300 |
| Resolved constant control | 0.169 / 0.209 | 0.319 / 1.053 | 0.100 / 0.200 |
| Difference of P50 values | **0.192** | **0.826** | **2.600** |

This difference includes parsing/compilation, evaluation, validation and subscription bookkeeping. It is **not** a measured direct-token implementation speedup. The constant control has no theme subscriptions. iOS sync load includes engine construction and first theme synchronization; Android Core and Web preset the theme before timing. Compare within a platform, not absolute load values across platforms.

Isolated batches measure all 21 distinct theme expression compilations and all 48 theme evaluation occurrences, without UI:

| Batch | Android Core | Web |
| --- | ---: | ---: |
| Compile all 21 | 0.366 / 0.930 | 0.100 / 0.200 |
| Evaluate all 48 | 0.231 / 0.627 | 1.900 / 9.600 |

The Web evaluation microbenchmark ran before the UI loops; its tail includes JIT/GC variability. Do not replace the directly measured whole-document or UI P95 with the sum of isolated P95s. Isolated iOS expression compilation/evaluation was not separately measured.

## Interpretation and limits

For this view, Web theme initialization has a measurable cost. `platform/web/expression.ts` validates/scans the entire context on every compiled evaluation, in addition to path lookup and dependency tracking. The findings support considering a direct theme-reference path, or avoiding repeated validation of an already validated immutable context. Source length alone is not a useful explanation. Native median overhead is below 1 ms in these runs and is smaller than view creation and frame scheduling. No direct-token optimization was implemented or timed, and the public syntax remains unchanged.

These are **warm-process new-instance measurements**, excluding application startup, network, bundle downloads and fixture reading. Both native harnesses create real UIKit/Android components in detached containers and force host layout. They do not measure GPU rasterization, compositor work, physical display presentation or time to first visible pixel. The Web harness mounts React/DOM and forces browser layout, also without measuring compositor presentation. Consequently, “UI ready” means component properties/layout are ready, not an onscreen frame timestamp.

Environment: Apple M5 Pro host; iPhone 18 Pro/iOS 27.0 arm64 simulator with Debug XCTest/app harness and prebuilt Release Core/Swift SDK; Android 15/API 35 arm64 emulator (`sdk_gphone64_arm64`) with Debug Kotlin instrumentation/app and Release C++ JNI/Core; Codex IAB Chromium 155 with a production Vite/React bundle. Simulator/emulator timings are not physical-device performance claims and must not be used as a platform ranking. iOS SDK manifest records pre-theme-commit `0ad781b` plus dirty sources; it was built during the theme implementation and contains that implementation. Runtime sources were unchanged after `6b64c72` except the standalone Web export entry. Android Core was rebuilt in Release from the current sources.

[Machine-readable results and environment](2026-10-09-theme-view.json) include all captured summaries. Native cases passed; Web checked mounted content and retained click state across all toggles. The Web benchmark passed TypeScript checking. Timing assertions are intentionally absent: the benchmark reports observations rather than imposing simulator performance thresholds.

## Reproduction

Web:

```sh
node testing/benchmarks/build_web_benchmark.mjs
python3 -m http.server 4187 --bind 127.0.0.1 --directory out/theme-benchmark-web
# Open http://127.0.0.1:4187/theme-benchmark.html in a foreground browser.
# The page runs automatically and writes JSON into #results.
```

The Web source is `examples/web/src/theme-benchmark.tsx`; its own production entry is `examples/web/theme-benchmark.html`. It is not part of the normal Demo entry or Cowork output.

Native UI sources: `examples/ios/Tests/ThemeBenchmarkTests.swift` and `examples/android/app/src/androidTest/java/com/templatex/demo/ThemeBenchmarkTest.kt`.

```sh
xcodegen generate --spec examples/ios/project.yml
set -o pipefail
xcodebuild test -project examples/ios/TemplateXDemo.xcodeproj -scheme TemplateXDemo \
  -configuration Debug -destination 'platform=iOS Simulator,id=<UDID>' \
  -derivedDataPath out/theme-benchmark-ios \
  -only-testing:TemplateXDemoTests/ThemeBenchmarkTests \
  -parallel-testing-enabled NO CODE_SIGNING_ALLOWED=NO 2>&1 | xcbeautify

python3 tools/build_demo.py android --config Release
cd examples/android
# Set JAVA_HOME to the installed JDK, then build and run only ThemeBenchmarkTest.
./gradlew :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell am instrument -w -e class com.templatex.demo.ThemeBenchmarkTest \
  com.templatex.demo.test/androidx.test.runner.AndroidJUnitRunner
adb logcat -d -s THEME_BENCH_ANDROID:I
```

The Android Core harness is `testing/benchmarks/theme_benchmark.cc`. Prepare inputs with `python3 testing/benchmarks/prepare_theme_fixtures.py`. Compile the harness using the selected NDK's `aarch64-linux-android26-clang++`, `-std=c++20 -O3`, repository and RapidJSON include paths, `-DRAPIDJSON_NAMESPACE=templatex_rapidjson`, the Release `libTemplateX.a`, `-static-libstdc++ -llog`. Push it and the compact expression/control/token fixtures to `/data/local/tmp/`; run it with those three JSON paths. This measures real Android native compilation/evaluation/document initialization, independently of Choreographer and UI.

Raw local evidence: `out/theme-benchmark-ios-final.log`, its xcresult, `out/theme-benchmark-android-final.log`, `out/theme-benchmark-android-metrics-final.log`, `out/theme-benchmark-android-core.json`, `out/theme-benchmark-web.json`. No concurrent benchmark was running during the final UI measurements; native core/Web captures and final native runs were sequenced. Initial pilot runs were superseded by the normalized-input native runs.
