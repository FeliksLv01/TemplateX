# Scrollbar visibility

`Scroll` and `List` accept `props.scrollBarEnable: boolean`. The default is `true`, preserving TemplateX's existing scrollbar behavior. Set it to `false` to hide the indicator while keeping scrolling enabled. The property supports expressions and incremental updates; removing it restores the default.

```json
{"id":"items","type":"Scroll","props":{"orientation":"horizontal","scrollBarEnable":false},"children":[]}
```

The property affects the component that owns the scroll viewport. A nonvirtual List is a flow container; when it sits inside a Scroll, configure the outer Scroll. A virtual List owns its viewport and consumes the property directly.

## Lynx reference

Source checkout: `../Lynx-A2UI/lynx`, revision `60e55bc5873216ca602773d9d66c80380dc065a0`.

- `core/renderer/dom/lynx_element_query_unittest.cc`: `scroll-bar-enable` is a component attribute retained as a boolean, rather than a layout style.
- `platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/scroll/AbsLynxUIScroll.java`: annotated property setter, default false.
- `platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/scroll/UIScrollView.java`: forwards the setter to AndroidScrollView.
- `platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/scroll/AndroidScrollView.java`: updates the native vertical scrollbar flag. This specific path does not establish horizontal Android propagation or all Android List variants.
- `platform/darwin/ios/lynx/ui/scroll_view/AbsLynxUIScroller.m`: registers the property setter.
- `platform/darwin/ios/lynx/ui/scroll_view/LynxUIScroller.m`: sets both native indicator flags, reset false.
- `platform/darwin/ios/lynx/ui/list/container/LynxUIListContainer.mm`: sets both indicator flags, reset false.
- `platform/darwin/ios/lynx/ui/list/lynx_collection/LynxUICollection+PropSetter.m`: legacy collection setter resets to true. Lynx list implementations do not have a single uniform default.

TemplateX keeps the boolean as a typed component property. Core marks paint/component updates without invalidating geometry; Yoga receives no new layout input. Swift updates UIScrollView/UICollectionView indicators, Kotlin updates ScrollView/HorizontalScrollView/RecyclerView scrollbar flags, and Web/Electron applies `scrollbar-width: none` plus the WebKit scrollbar pseudo-element. Overflow behavior stays unchanged. This does not prune nodes or disable scroll input.

The intentional differences are TemplateX's camelCase JSON spelling and default true for compatibility with existing TemplateX documents. Native consumers additionally restrict the enabled indicator to the active orientation.

## Verification — 2026-10-12

- Core: 24/24 tests passed, including expression updates, identity retention, no additional layout requests, invalid-value rollback, default restoration and component applicability.
- Web: existing renderer regression suite passed; targeted Scroll and virtual List checks verified hidden/shown computed styles, scrolling while hidden, retained DOM identity and offsets, defaults and invalid-value rollback.
- iOS: binary SDK build passed. Targeted native Scroll/List test passed (1/1) after reinstalling the simulator test app to resolve a stale XCTest bundle path. Checks cover defaults, hiding both indicators, enabled scrolling, orientation changes, property removal and retained host identity.
- Android API 35: targeted native Scroll/List instrumentation passed (1/1); JNI build passed.

No real-device validation or performance benchmark was performed for this change.
