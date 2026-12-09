# Public API naming and platform boundaries

The native `api/` directories group host entry points. The public `NativeRenderer` lives in `renderer/`. Swift clients import `TemplateX`, and Android clients use `com.templatex.android` across all five source directories.

The common application contract is loadTemplate / updateData / close, with instance-owned state, host-supplied resources and recoverable input errors. Common responsibilities do not require identical names or representations across languages. Native host APIs use Template-prefixed names. Renderer, component and view helpers use unprefixed names, including the public NativeRenderer. Web uses ES module exports and semantic names; a host can alias imports when necessary.

| Responsibility | iOS (module TemplateX) | Android (com.templatex.android) | Web package entry |
| --- | --- | --- | --- |
| Application view | TemplateView | TemplateView | TemplateView / TemplateViewHandle |
| Headless prefetch | TemplatePrefetcher | TemplatePrefetcher | — |
| Host action | TemplateActionEvent | TemplateActionEvent | — |
| Internal assembly | TemplateRender | TemplateRender | TemplateRender (not exported) |
| Low-level engine | TemplateEngine | TemplateEngine | TemplateEngine |
| Renderer | NativeRenderer | NativeRenderer | DOMRenderer |
| Custom registration | TemplateComponentRegistry | TemplateComponentRegistry | ComponentRegistry |
| Theme configuration | TemplateConfiguration | TemplateConfiguration | Configuration |
| Theme values/provider | TemplateThemeFont / TemplateThemeTokens / TemplateThemeTokenProvider | TemplateThemeFont / TemplateThemeTokens / TemplateThemeTokenProvider | ThemeFont / ThemeTokens / ThemeTokenProvider |
| Host services | TemplateServiceCenter.shared | TemplateServiceCenter | ServiceCenter |
| Telemetry | TemplateMonitorService | TemplateMonitorService | MonitorService |
| Host logger | TemplateLogService / TemplateConsoleLogService | TemplateLogService / TemplateLogcatLogService | LogService / consoleLogService |
| Image boundary | TemplateImageRequest / TemplateImageLoader / TemplateImageLoadTask | TemplateImageRequest / TemplateImageLoader / TemplateImageLoadTask | ImageLoader / ImageRequestOptions / browserImageLoader |
| Logging | TemplateLogging / TemplateLogLevel | TemplateLogging / TemplateLogLevel | TemplateEngine.setLogCallback / LogCallback / LogLevel |
| Diagnostic values | TemplateRenderSnapshot / TemplateJSONValue | JSONObject | RenderSnapshot / RenderNode / JSONValue |
| Optional A2UI path | TemplateA2UIEngine | TemplateA2UIEngine | A2UIAdapter |

## Registering host services

Register the image loader, logger and monitor at application startup. A view-specific image loader takes precedence over the registered one. Native views resolve their loader at construction and complete missing images with nil/null when no loader is registered. Web defaults to browserImageLoader and passes fit and placeholder hints as an optional third load argument. Native TemplateImageRequest carries an optional target size (UIKit points or Android pixels, zero on Android when unknown), fit/content mode and placeholder. The request overload delegates to the original URL method for existing loaders. TemplateX defines only the host service interfaces and does not bundle concrete third-party image library implementations; hosts implement `TemplateImageLoader` (or `ImageLoader`) against their own image stack (for example SDWebImage, Kingfisher, Glide, or Coil) — see the demo implementations in `examples/ios/SDWebImageLoader.swift` and `examples/android/app/src/main/java/com/templatex/demo/GlideImageLoader.kt`.

Native logger registration returns the result from TemplateLogging and preserves the previous service on failure. Web engines use the global logger until setLogCallback installs an instance override. Passing null restores fallback. Call reset() to clear the host services and restore platform defaults.

View telemetry reports elapsed milliseconds from submission to the render batch callback. A coalesced batch can report both template.load and template.update, once per kind. The interval excludes waiting for an initial native viewport. Render failures use the render domain and also reach the existing error callback. Browser layout and image download time are outside the measurement.

The service lookup follows Lynx’s Android `platform/android/service_api/src/main/java/com/lynx/tasm/service/LynxServiceCenter.java` and Darwin `platform/darwin/common/lynx/public/service/LynxServiceImageProtocol.h` consumed by `platform/darwin/ios/lynx/ui/image/LynxUIImage.mm`. TemplateX exposes typed slots for its three host capabilities and keeps JSON property resolution and layout in their existing engines.

## Intentional differences

- Swift `view(for:)` and Kotlin `viewForId` use platform naming conventions. Web hosts use their DOM ref and scoped queries. UIKit CGSize and Android SizeF report native point/dp sizes; Web onRendered reports committed node count. Browser layout can finish after that callback.
- UIKit deinitialization closes its engine; Android owners must explicitly close permanently disposed views. React unmount closes its owned engine. Temporary native detach/reparent does not dispose the instance. React StrictMode's discarded setup cannot commit into the replacement.
- Native layout uses Yoga with a supported viewport range; Web uses CSS width and text reflow. No fake resize work or mobile width thresholds are added to Web.
- Native logging is process-wide. Web logging supports an engine-scoped override of the host default. Its string-literal levels correspond to the native warning/error enum values.
- Native image tasks expose cancel(); the browser loader returns a cancellation closure associated with an HTMLImageElement. Native resources remain host-injected; browser loading retains its existing default adapter.
- Native A2UI entries assemble message processing with an engine. The Web A2UIAdapter converts supported complete messages into template input; host delivery/application remains explicit. A converter is not renamed to Engine merely to match another platform.
- The synchronous iOS regression engine remains Testing SPI. Shared snapshot and JSON types live in TemplateRenderSnapshot.swift and TemplateJSONValue.swift, independent of that testing implementation.

## Files and distribution

Native filenames match their primary type, such as TemplateConfiguration in api/ and NativeRenderer in renderer/. Closely related declarations may share the primary owner's file (theme values with configuration, image task with loader). Swift's text view owns its private text layout helper; Android's reusable NativeTextMeasurer has its own file. Generated Catalog types remain in their existing generated files.

Web files use snake case and match their primary role: template_view.tsx, template_render.ts, template_engine.ts, dom_renderer.tsx, component_registry.ts, configuration.ts, image_loader.ts and node_store.ts. platform/web/index.ts is the source and package entry; internal assembly is not exported. Lower-camel helper functions such as compileExpression follow JavaScript convention.

The iOS distribution remains a single TemplateX.xcframework with arm64 device/simulator slices; Android remains its independent library/AAR. Web exports JavaScript, declarations and CSS with React peers. The shared TemplateAssembler and exported TemplateX* C ABI retain their established names. No template JSON, Catalog properties, expressions, mutation schemas, scheduling model or drawing behavior changes are implied by this naming pass.

Old public names are removed rather than retained as aliases. Update imports, filenames and host implementations together, then rebuild dependent applications. SDK consumer builds and application regressions are the acceptance evidence; this audit does not claim new platform capability or visual/performance equivalence.

## Audit validation (2026-10-27)

- iOS: rebuilt the single arm64 device/simulator XCFramework; both isolated pure Swift consumers compiled/linked using view, loader, configuration/theme/provider and logging APIs without private Core imports. All 51 hosted unit tests and the two actual Scroll/typed List and theme-switch UI tests passed. Swift strict formatting passed. Existing implementation-only/deprecation/test deployment-target warnings remain.
- Android: Debug application/test compilation, Release AAR, application/library lint and all 51 API 35 arm64 instrumentation tests passed. AAR inspection confirmed the new configuration/theme/image/logging/native-view classes and absence of their former classes. A separately minified Release application cold-launched, updated state on a real click, and retained state through a dark-theme switch.
- Web: production build, full Chrome regression (including 22 TemplateView lifecycle assertions), generated contract/format checks, and the isolated exported-package consumer passed. The latter compiles the new configuration, theme, loader, log and diagnostic types with library checking enabled, then bundles and exercises the package in Chrome. Vite retains its existing large-chunk warning.

This pass changes naming, source ownership and an Android logging facade. It does not change shared Core/C ABI, template data, expression behavior or drawing. Physical devices, Android API 26, additional browsers/React versions and performance measurements were not rerun.


## iOS keyed list edits

`TemplateView.applyListEdit(_:)` and `TemplateEngine.applyListEdit(_:)` accept a JSON edit against a top-level data array. Each row must have a unique, nonempty string key. Replacement supplies the complete new row. Insertion can specify the key to insert before, or omit it to append.

```swift
view.applyListEdit(#"{"field":"rows","replace":{"key":"a","type":"article","title":"Edited"}}"#)
view.applyListEdit(#"{"field":"rows","before":"a","insert":{"key":"b","type":"article","title":"New"}}"#)
```

Edits are ordered with data patches, including while a view is waiting for its first nonzero width. Missing targets, duplicate insertions and invalid bindings report an error through the existing callback. The engine validates the candidate before publishing it. Only the edit crosses the input boundary; validation and structural bindings can still inspect the full array. UIKit applies a contiguous insertion to the collection view when the retained metadata matches, then restores the reading anchor.

### Apple headless prefetch

Call `TemplatePrefetcher.prefetch(key:json:width:initialListCount:completion:)` before creating a
view. Completion runs on the main thread and reports whether the result entered the cache. Omitting
the key enables content-based lookup. Load the same JSON with `view.loadTemplate(json, prefetchKey: key)`.
A matching first load applies the prepared native batch before returning, including the rendered size.
Different widths, theme snapshots, JSON, previous loads, buffered data updates or custom registrations use the ordinary
asynchronous load path. The prepared initial list window defaults to 16 rows and the mounted list
continues to adjust its window normally.

The batch overload accepts an array of `TemplatePrefetcher.Request` and returns success flags in
input order. It schedules the first 20 requests. Remaining entries report false. Each completed
entry can be consumed once. The process-wide cache holds the 20 most recently prepared entries.
Use `cancel(key:)` for an explicit key or `clear()` for all entries and outstanding reservations.

## Native binary templates

The host compiler and native runtime support TXB1. C++ callers can use `CompileTemplateToBinary`, `CompileTemplateToBinaryCached`, `TemplateAssembler::LoadBinary` and `Shell::LoadBinary`. At the C boundary pass a pointer and byte count to `TemplateXLoadBinary`; compiler output is borrowed from the engine. Swift exposes compilation through `TemplateEngine.compileTemplateToBinary(_:cacheDirectory:)` and loading through `TemplateView.loadBinaryTemplate(_:data:prefetchKey:)`. Binary prefetch accepts the same bytes, data, width and key as the eventual mount. See the [wire and cache details](../core/binary/README.md).

### Android prefetch and binary loading

Submit `TemplatePrefetcher.prefetch(key, json, width)` or
`prefetch(key, txbBytes, dataJson, width)` on the main thread. The completion
receives a Boolean on the main thread. The list overload accepts mixed
`Request.Json` and `Request.Binary` entries, processes the first 20 on one
background executor, and returns flags in input order. Each request can set
`initialListCount` (default 16). Use a nonempty key, `cancel(key)` to invalidate
one reservation, or `clear()` to discard all pending and ready entries.

Use `TemplateView.loadTemplate(json, prefetchKey)` or
`TemplateView.loadBinaryTemplate(txbBytes, dataJson, prefetchKey)` to consume a matching
first load. The engine also accepts an explicit logical width. A hit mounts
synchronously once the width is known. Differences in content, business data,
width, theme, or measurement policy fall back to ordinary loading. Preparation
uses the system display density. Hosts with a different context density measure
on their own layout runner. Both formats support subsequent data updates.

## Native template events and host actions

On Apple and Android, an event listener accepts either the existing `action: "set"` with `params`, or an ordered `actions` array. Both JSON and TXB1 templates support the same listeners. A node that supports `press` also supports `longPress`, including capture, target, bubble and `stopPropagation`. Image, input and change events keep their target-only behavior.

```json
{
  "events": {
    "longPress": {
      "actions": [
        { "type": "setState", "params": { "selected": "${item.key}" } },
        { "type": "track", "params": { "id": "${data.selected}", "position": "${index}" } },
        { "type": "openMenu", "when": "${data.menuEnabled}", "params": { "source": "${event.target}" } }
      ],
      "stopPropagation": true
    }
  }
}
```

Each step requires a nonempty string `type`. An omitted `when` defaults to true. A false condition skips parameter evaluation. Omitted parameters default to an empty object. Expressions read the current data, row, index and event. A successful `setState` merges its object before the next step. `editList` uses the same keyed edit as the standalone API, for example `{"field":"rows","insert":{"key":"b","type":"note"},"before":"a"}`. Indexed replacement reuses the row edit path. Inserting before a key also shifts later positions.

Adjacent legacy listeners retain snapshot evaluation and a single merged patch. A chain first commits pending legacy writes. A failed step stops dispatch. Earlier successful writes persist, and host actions are delivered only for a successful dispatch. Host actions carry the original target ID and input event name through bubbling. The Shell delivers one ordered batch per dispatch on the UI runner independently of render-frame coalescing. Each record invokes the general callback followed by the handler registered for its type.

The gesture routing follows Lynx's `core/renderer/events/touch_event_handler.cc`, `platform/darwin/ios/lynx/event/LynxEventEmitter.mm` and Android `behavior/TouchEventDispatcher.java`. TemplateX resolves JSON listener expressions in Core and sends host actions through Shell because mobile templates run without a JavaScript actor.
