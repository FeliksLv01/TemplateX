# Global theme configuration

TemplateX exposes one host-owned `themeTokenProvider` per native process or Web JS realm. Register it before creating engines. `snapshot()` returns immutable values: `color` maps token names to `#RRGGBB` or `#RRGGBBAA`; `font` maps names to `{fontSize, fontWeight, lineHeight?}`. Each group allows at most 256 tokens, names have a 64-character limit (Core counts UTF-8 bytes). Font size is 1–256 logical units, weight is a multiple of 100 from 100–900, and optional line height is 0–512. This slice uses system fonts; font families, downloadable fonts and asynchronous font readiness are not implemented.

```swift
try TemplateConfiguration.configure(themeTokenProvider: hiProvider)
// After the host changes appearance or its font scale:
try TemplateConfiguration.refreshTheme()
```

```kotlin
TemplateConfiguration.configure(hiProvider)
TemplateConfiguration.refreshTheme() // Main thread
```

```ts
TemplateConfiguration.configure({ themeTokenProvider: hiProvider });
TemplateConfiguration.refreshTheme();
```

Swift configuration is `@MainActor`; Android configuration requires the main thread. Web/Electron configuration is local to each renderer realm: the host must forward changes through its existing IPC mechanism. No native UI objects or business theme SDK dependencies cross into Core. Hosts resolve dynamic UIColor, Android resources or CSS variables into snapshot values before returning them.

## Template usage and updates

```json
{"id":"title","type":"Text","props":{"text":"Hello"},"style":{"color":"${theme.color.textTitle}","fontSize":"${theme.font.h6.fontSize}","fontWeight":"${theme.font.h6.fontWeight}"}}
```

`theme` is a read-only expression scope separate from `data`, also available inside reusable components and List cells. Business data cannot overwrite it. No new template envelope or Catalog type-generation syntax is introduced. Pure color changes use existing appearance mutations; font metrics follow measurement/layout invalidation. Unchanged snapshots do not reevaluate bindings. IDs, element/view identity and data survive theme changes.

Native asynchronous engines observe global changes and enqueue snapshots in their existing ordered engine task stream. The synchronous Swift document API picks up the current global snapshot on the next public document operation. Web engines observe changes through their existing mutation queue. Closing an asynchronous/native or Web engine removes its subscription. A malformed provider snapshot fails before publication; an otherwise valid snapshot missing a referenced token fails that engine's evaluation and preserves its previous valid theme/tree. This is per-engine rollback, not a transaction across all open engines; native failures are reported asynchronously through the engine error callback. Templates can explicitly use `??` to provide a fallback.

Font size and line height use points on iOS, logical dp converted to physical px on Android, and CSS px on Web. Android Text and Button no longer add `scaledDensity` on top of these resolved metrics. A host provider must apply its intended system/app font scale exactly once. In Electron, retain the existing Chromium zoom mechanism and do not multiply snapshot CSS font metrics by the same zoom factor. Independent Demo controls scale font metrics once by 1.25.

## Field-aware token lookup (2026-10-09)

The public JSON syntax is unchanged. Core (iOS/Android) and the TypeScript runtime (Web/Electron) extract static `theme.color.<token>` and `theme.font.<token>.<metric>` paths from the compiled AST on load, without regex or a second source parser. Only color style fields (`color`, `backgroundColor`, `borderColor` and the four edge colors) and font style fields (`fontSize`, `fontWeight`, `lineHeight`) use direct lookup, with matching color/font namespaces. A scalar borderColor token is supported; array/nested border/shadow values retain general evaluation.

The lookup bypasses general evaluator context scanning and AST execution. Load still compiles/validates distinct expressions once, preserving syntax rejection and the 256-expression budget, including sources also used by text/events. Text, URLs, layout dimensions, custom props, events and complex/optional/dynamic-index expressions retain general expression evaluation. Whitespace, parentheses and literal string-key indexing can resolve to the same static AST path. Pure lookup registers the full leaf JSON Pointer dependency and fails on missing tokens. Existing validation, transactional rollback, component/List scopes, persistent identity and paint versus measurement invalidation remain in force. The diagnostic `BindingEvaluations()` counts both general expressions and direct lookups.

Reference: Lynx `core/renderer/css/css_variable_handler.cc::GetCSSVariableByRule` and `core/renderer/dom/attribute_holder.cc::GetCSSVariableValue` combine lookup with dependency tracking. TemplateX uses its validated immutable global snapshot and explicit token paths; it does not implement CSS cascade/inheritance. Platform consumers continue receiving the existing typed mutation batches, so no new Swift/JNI/DOM transport is introduced.

## Example theme and host adapters

The shared `examples/shared/example-theme.json` contains synthetic light/dark colors and typography for the standalone demos. It is authored for this repository and does not extract resources from a host application. The theme fixture demonstrates semantic colors, state retention, dark/light switching and font scaling on all three platforms. Host applications may supply their own `TemplateThemeTokenProvider` through the public API.

## Reference design

Lynx references: `core/renderer/dom/style_resolver.cc::HandleCSSVariables`, `core/renderer/dom/attribute_holder.cc`, `core/renderer/dom/element.cc`, `platform/darwin/ios/lynx/ui/text/LynxUIText.m`, and Android `BaseTextShadowNode.java::setFontSize/setColor`. TemplateX follows separation of resolved values, paint dirtiness and text measurement dirtiness; it does not import CSS variable cascade or Lynx runtime. GaiaX supplies useful host extension points for color/size/font-family, but its checked-in iOS font-token call is commented out and is not evidence of complete cross-platform typography support.

## Verification (2026-10-09)

Working base: TemplateX `0ad781b` (uncommitted changes). Commands from the repository root unless noted:

- `cmake --build out/cmake/host --parallel` and `ctest --test-dir out/cmake/host --output-on-failure`: 21/21 passed. The added C ABI null/reentry assertions also passed in a targeted `c_api_boundary_test` run.
- `cmake --preset sanitize`, `cmake --build --preset sanitize --parallel`, `ctest --preset sanitize`: ASan/UBSan 20/20 passed, including theme rollback, measurement and List-window tests.
- `python3 tools/check_exported_symbols.py out/cmake/host/lib/libTemplateX.dylib` and `python3 tools/check_yoga_symbols.py out/cmake/host/lib/libTemplateX.a`: passed.
- Installed host package into `out/cmake/install`, configured `testing/package_consumer` with that prefix, built and ran `core_consumer`/`expression_consumer`: passed, including the new public `TemplateAssembler::UpdateTheme` method.
- `python3 tools/generate_component_properties.py --check`, `python3 tools/generate_expression_ts.py --check`, edited C++ clang-format check and strict Swift SDK lint: passed.
- `python3 tools/build_apple_xcframework.py`: iOS device/simulator archives and exported textual Swift interface validation passed. Regenerated the Demo with `xcodegen generate`; `xcodebuild clean test ... -destination 'platform=iOS Simulator,id=F6086A4C-23F3-433D-82C5-9FE988A3744F' -only-testing:TemplateXDemoTests` and the selected theme UI test used `set -o pipefail` and `xcbeautify`. iPhone 18 Pro / iOS 27.0: 38 unit tests and one theme UI test passed. The UI test uses accessibility IDs for custom text views.
- Started Vite in `examples/web`; `npm test --prefix examples/web` and `npm run build --prefix examples/web`: passed, including global theme instances, retained DOM identity/state, metric relayout and teardown.

Visual evidence is under `out/evidence`: Web and iOS light/dark/large screenshots. Android light/dark/large screenshots were also inspected after correcting TextPaint density shadowing. These checks do not establish pixel equality, production host integration or Electron IPC behavior.


Android final gate: `python3 tools/build_demo.py android`, then `JAVA_HOME=/opt/homebrew/opt/openjdk@17/libexec/openjdk.jdk/Contents/Home ./examples/android/gradlew -p examples/android :app:assembleDebug :templatex:lintDebug :app:connectedDebugAndroidTest`: **37/37 passed**, lint/build passed on TemplateX_API35 / Android 15 arm64. A first visual pass caught TextPaint's inherited `density` shadowing the measurer's device density; the fix explicitly qualifies the outer density, and a new native width assertion compares resolved metrics with TextPaint at physical pixel size. The complete device suite was rerun after this correction. Final screenshots and accessibility inspection confirm normal/large text, dark colors and retained clicked state.

### AST recognition follow-up

Compiled expressions expose immutable static member-path metadata, computed once from the validated AST. Only an identifier followed by non-optional accesses with literal string keys qualifies. Calls, computed keys, optional chains and operators produce no static path. This metadata is generic; template runtimes apply the existing color/font field and namespace policy. No regex or source splitting is used to recognize theme references. The earlier benchmark numbers predate this follow-up and must not be presented as measured regex-removal gains.

Current AST-version measurements are recorded in [the three-platform AST benchmark report](benchmarks/2026-10-09-theme-ast.md). No additional speedup from removing string recognition was established; the main gain remains direct property-token evaluation.

### Initial mount latency

Native `UIOperationQueue` now schedules its first successful pending commit with a normal asynchronous UI task, after Engine/Layout work is complete. Later updates retain the existing animation-frame batching. This removes a post-layout frame wait from initial mounting without moving evaluation/layout onto the UI thread or making Load synchronous. The native platform frame schedulers, renderers and transport remain unchanged. FIFO operation merging, stale request rejection, callback reentry and close cancellation remain covered by Core tests. Reference and traced platform path: [Lynx layering audit](lynx-layering-audit.md#2026-10-09-initial-native-commit-scheduling).

Measured native first-mount readiness after this change: iOS P50/P95 4.361/6.547 ms, Android 9.464/24.426 ms for the same 19-node View. See [initial mount report](benchmarks/2026-10-09-initial-mount.md) for controls, full regression results and presentation/tail limitations.
