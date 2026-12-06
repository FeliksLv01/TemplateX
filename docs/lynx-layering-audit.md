# TemplateX rendering chain and Lynx alignment (2026-09-29)

## Web Button alignment correction (2026-10-07)

The Web `Paint` component reused `textStyle()` for Button and Text, which assigned a left-aligned Button title. Catalog `textDetail.textAlign` applies to Text, while Button uses `textBase` and has no public alignment override. The Web renderer now applies centered Button titles, matching `TXButtonUI`'s Android `Gravity.CENTER` and iOS UIButton behavior. Text alignment is unchanged; no Core or generated contract change is needed. Renderer regression assertions cover both defaults. Reference paths: Lynx `core/renderer/css/parser/enum_handler.cc` (`ToTextAlignType`), Darwin `LynxBaseTextShadowNode.m` (alignment conversion), and `LynxTextRenderer.m` (paragraph layout and painting). This is a component-specific native button default, not a change to Lynx-style generic text alignment. Mobile code was inspected; this change is Web-only and does not claim new mobile device validation.

## Baseline and scope

The `component` branch (`9d8f820` at audit start) has pre-existing tracked edits and untracked platform UI,
border, shadow, sample, and test files. This audit treats those files as work in
progress. No cleanup or commit is part of this change. The comparison is against
the local `../Lynx-A2UI/lynx` checkout (`60e55bc`); it is a source comparison, not a claim
of equivalent rendering.

## Current call chain

1. `TemplateAssembler` parses JSON and resolves expressions into `ElementData`
   (`core/renderer/template_assembler.cc`, `core/renderer/dom/element_data.cc`).
   `PropertyCatalog` validates and normalizes named props and styles.
2. `ElementManager` retains `Element` identity, compares resolved values,
   marks paint/measure/layout/structure/event dirtiness, and emits ordered
   `CreateNode`, `SetProperty`, `SetEvent`, child and deletion mutations
   (`core/renderer/dom/element.cc`, `element_manager.cc`).
3. `LayoutContext::Apply` validates and retains records, tracks layout dirty
   nodes, and updates Yoga topology. `Render` prepares changed Yoga inputs,
   calculates frames, and appends changed relative `SetLayout` operations
   (`core/renderer/ui_wrapper/layout/layout_context.cc`,
   `core/layout/yoga/yoga_layout_engine.cc`). Paint-only property updates
   bypass Yoga. `Shell` passes the `RenderBatch` through `PaintingContext`.
4. iOS `DocumentEngine`/`AsyncDocumentEngine` and Android `Runtime` decode the
   batch and call their `NativeRenderer`. The renderer owns identity, hierarchy,
   root attachment, frame assignment, and teardown. `TXPlatformUI` owns native
   view creation and component updates, while `TXViewStyler` and painters draw
   shared appearance. Web `template_assembler.ts` evaluates JSON and expressions
   in TypeScript; `template_engine.ts` batches mutations into `NodeStore`, and
   `dom_renderer.tsx` owns DOM hosts, maps style to CSS, and
   renders content. Web deliberately uses browser flex layout, not Yoga.

| Stage | Local Lynx path and observed responsibility | TemplateX alignment / gap |
| --- | --- | --- |
| Input and property conversion | `core/renderer/dom/style_resolver.cc`, `core/renderer/utils/prop_bundle_style_writer.cc`, `core/renderer/dom/fiber/fiber_element.cc`: resolve style and prepare property bundles before platform painting. | `PropertyCatalog` validates named JSON properties and `ElementData` retains resolved typed fields. The mutation wire format still uses property names. No Lynx CSS cascade or JS parser is needed for the JSON contract. |
| Element state and invalidation | `core/renderer/dom/element.cc`, `core/renderer/dom/fiber/fiber_element.cc`: persistent Element identity and separate style/attribute/event dirtiness. | `Element` retains identity and scopes but had over-broad paint marking; narrowed in this pass. |
| Layout | `core/renderer/ui_wrapper/layout/layout_node.cc`, `layout_context.cc`: layout node dirtiness and separately prepared layout input. | `LayoutContext` retains records and prepares dirty nodes for Yoga; mobile's Yoga is intentional instead of Lynx Starlight. |
| Painting operations | `core/renderer/dom/element_manager.cc`, `core/renderer/ui_wrapper/painting/ios/painting_context_darwin.mm`, `android/painting_context_android.cc`: queue native create/update/layout/remove work. | `MutationBatch` is ordered and owns its values; `PaintingContext` forwards a batch. TemplateX operations are fewer and keep names for JSON interoperability. |
| Platform UI | `platform/darwin/ios/lynx/ui/LynxUI.m`, `ui/image/LynxUIImage.mm`; `platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/LynxUI.java`, `ui/image/UIImage.java`, `ui/text/UIText.java`: platform UI and component-specific setters/resources. | `TXPlatformUI` now owns native component state and creation. Shared appearance is separate, while some image callbacks still originate in Renderer and native property routing is still broad. |
| Web | No directly equivalent Lynx DOM renderer in this checkout. | `NodeStore` retains atomic JSON mutations; React owns contents and DOM/CSS owns layout. Compare only common update concepts, not source parity. |

## Concrete issues and target ownership

| Priority | Current issue | Target owner and boundary | Lynx reference |
| --- | --- | --- | --- |
| P1 | iOS/Android platform components re-read string keys from generic `props`/`style` on every update. `TXRenderNode` keeps dictionaries/JSONObjects; Text, Image and Button decode them again. | Decode known properties when applying `SetProperty`; retain typed component state in the platform node. Keep raw maps only for custom component input and paint features still requiring structured values. Component UI consumes typed state. | `core/renderer/dom/element.cc` (attribute/style dirtiness), `core/renderer/dom/fiber/text_element.cc`, `image_element.cc`; `platform/darwin/ios/lynx/ui/LynxUI.m`, `ui/image/LynxUIImage.mm`; `platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/LynxUI.java` |
| P1 | Both native renderers collect one `changed` set and call event, component and full visual styling after any property, event or frame change. Android also schedules repaint for every layout operation. | Renderer routes changes by concern; `TXPlatformUI` retains state and applies component, interaction and appearance changes separately. Layout operations set frames and trigger size-dependent drawing only when dimensions change. | `core/renderer/dom/element.cc` dirty bits and layout update; `core/renderer/ui_wrapper/painting/ios/painting_context_darwin.mm`, `android/painting_context_android.cc` |
| P1 | Shared border/shadow/clip logic is in platform stylers and component UI still partly lives in Renderer (image event handle lookup, Button enablement). | Put component content, resource lifecycle and component events in component UI; keep common appearance in reusable painter/styler; Renderer owns only batch ordering and hierarchy. | `platform/darwin/ios/lynx/ui/LynxUI.m`, `ui/image/LynxUIImage.mm`; `platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/LynxUI.java` and image UI |
| P2 | Core `Element` marks paint on every unequal resolved data object, including event/layout-only changes. Painting mutations and layout invalidation are distinct, but this dirty bit overstates work. | `Element` marks scopes from the changed typed fields; `ElementManager` emits only changed mutations. | `core/renderer/dom/element.cc` dirty flags; `core/renderer/ui_wrapper/layout/layout_node.cc` |
| P2 | Web `Paint` clears and rebuilds `cssText` for any store notification, even if only an event handle changed. | `NodeStore` retains concern-specific changes; DOM host applies changed style/content/event separately. | No directly equivalent Lynx Web renderer exists in this checkout. Compare Lynx's Element dirty scopes and native painting operation separation conceptually; TemplateX uses React/DOM and browser layout. |
| P2 | Delete can materialize a never-mounted iOS node before releasing it. | Destruction releases resources of an existing native view without creating a view. | `core/renderer/ui_wrapper/painting/native_painting_context_platform_ref.cc`; native UI removal paths above. |

## Intended differences

- TemplateX accepts a versioned JSON document and A2UI adaptation, so parsing
  and expression evaluation stay before `Element`; Lynx's JS/Template runtime
  and CSS cascade are not imported.
- TemplateX keeps string-named `SetProperty` in the cross-platform batch for
  its current JSON contract. Known properties become typed at the platform
  boundary. Custom component props remain dynamic by registration.
- Mobile keeps Yoga commit `403c3632a198eac10694c6ec6ba6676fb43dcb76`.
  Web/Electron intentionally map the supported style subset to CSS Flexbox, so exact Yoga/browser layout equality needs separate
  fixtures and visual verification.
- TemplateX's supported border/shadow subset is narrower than Lynx CSS; source
  similarity does not establish equivalent pixels, clipping or event hit tests.

## Refactor order and gates

1. Lock the baseline with existing Core, iOS, Android and Web builds/tests;
   record device availability separately.
2. Convert known native component properties to persistent typed state at
   mutation application. Verify mutation removal/defaults and dynamic updates.
3. Route native platform updates by property, event and layout concern; move
   component-specific event/resource behavior into component UI. Verify all
   three platform builds/tests after each completed slice.
4. Narrow Core paint dirtiness and add focused layout/paint invalidation tests.
5. Reduce Web style churn while retaining NodeStore atomic publication and
   browser layout. Verify Web tests and cross-platform samples.
6. Compare border, radius, shadow and clipping on simulator/emulator/device.
   The Android Java-to-Kotlin shadow migration specifically requires a device
   visual regression; compilation alone is insufficient.

Open verification: current comparison has not established pixel equality with
Lynx, physical-device shadow parity, accessibility parity, or all event hit
test behavior. Keep these as explicit follow-up evidence, not build claims.

## Work and verification in this pass

- Native Text, Image and Button now read retained typed state for their common
  content fields. Known values are decoded once when applying a property
  operation; raw props/style remain for custom components and shared appearance.
  Image load/error actions also use retained handles.
- Event-only native mutations update interaction without repainting content or
  appearance. Android position-only frame updates avoid a full style refresh.
  iOS deletion no longer materializes an unattached view before release.
- Core now sets paint dirtiness from changed visual properties rather than
  unconditionally for any unequal `ElementData`; action-only and layout-only
  changes keep their own scopes. Web separates DOM style application from
  interaction updates, so event-only notifications do not reset `cssText`.
- Native renderers now classify known property mutations into component,
  appearance, and interaction updates. Changed borders refresh both painter
  and content insets; generic/unknown properties still use the full path.
  The Android partial path updates the border before text/image content.
- iOS text content updates preserve the already applied background and
  overflow style; a focused XCTest covers this boundary.
- Core host build and 18 tests passed; Web tests and production build passed;
  iOS simulator build and 28 tests passed; Android Kotlin-only gate, Debug build, lint and 24
  emulator instrumentation tests passed. Swift files pass repository
  `swift-format` lint. These gates were rerun after the final event routing
  change; see the final verification record in the task summary.
- An Android API 35 emulator rendered `shadow-layers.json`; screenshot:
  `out/android-shadow-emulator.png` (local ignored output). Compared visually
  with the earlier same-emulator Kotlin capture at
  `out/evidence/android-shadow-layers.png`, the outer and inset shadows, image
  clip, frame and text placement remain visibly consistent. Status-bar time
  differs. There is no preserved pre-migration Java screenshot on the same
  device, so Java-to-Kotlin pixel parity remains unverified.

## Generated component projection, 2026-09-29

- `catalog/component-properties.toml` now composes built-in component groups.
  The generator emits dedicated Text, Button, Image and container property
  projections for Swift, Kotlin and TypeScript. Text/Image/Button consumers
  use those dedicated types; their image callbacks read the generated handles.
- The same catalog now includes border, corner radius and shadow fields. Its
  platform projections decode structured JSON once at mutation application.
  iOS `TXBorderPainter`/`TXShadowPainter`, Android `TXBorderDrawable`/
  `TXShadowFrameLayout`, and Web `border_style.ts` consume typed values instead
  of repeatedly looking up those string keys while painting. Border width and
  style updates are routed to both component content and appearance because
  they change native text/image insets as well as the border.
- A simulator test exposed a missing `backgroundColor` group on Text. The
  catalog now applies it to every built-in visual component; the focused
  content-update test passes again.
- Verification after this slice: host Core 18/18; iOS simulator XCTest 28/28
  via `xcbeautify`; Android API 35 instrumentation 24/24 plus Kotlin-only and
  lint gates; Swift strict formatting. The Web suite and production build are
  reported separately in the task summary. Android shadow fixture was also
  rendered on the same emulator and visually compared to the earlier Kotlin
  screenshot. No Java-era same-device baseline or Lynx pixel comparison exists.

At this point, remaining slices were component-owned image callback dispatch,
Web incremental changes within a style object, and a single Core/platform
Catalog source. The 2026-09-30 correction below updates the Web status.
The generated platform projection does not currently define Core validation
or generic custom component input.

## Development contract and Core applicability, 2026-09-29

`CONTRIBUTING.md` now specifies ownership, the component/property change path,
format rules, verification commands, and evidence requirements. To prevent a
known Core/platform applicability split, the TOML generator also emits
`core/component/generated_property_support.inc`. Core uses it for the covered
built-in properties, while explicit `coreCustom` group metadata retains the
previous generic support on registered custom nodes. A platform-only property
must be marked `core = false`. The generated Core file passes `.clang-format`.

This change allows Text background color through ordinary JSON document input,
matching its typed platform projection. The Core catalog test now checks the
covered visual components and renders Text background color. After rebuilding
Core for host, iOS, Android and Web, the host suite passed 18/18, iOS simulator
XCTest 28/28, Android API 35 instrumentation 24/24 with assemble/lint gates,
and Web browser/typed renderer tests plus production build passed. This is a
contract alignment and development rule, not a claim that validation, events,
layout, custom registration, or cross-platform pixel equality have been generated or established.

## Web runtime and verification correction, 2026-09-30

The default Web/Electron demo now parses JSON and evaluates expressions in
TypeScript. Ordinary data patches reevaluate only bindings whose recorded
expression reads intersect the patch, then emit changed property mutations.
Structural changes rebuild and compare the affected subtree. This supersedes
the earlier Web full-tree update behavior. Incremental tests cover unrelated
patches, branch dependency changes, repeated list entries, rollback, and
preservation of unaffected nodes. Style-object updates still need a narrower
DOM application path; the current React consumer may reset `cssText` for a
style mutation. Component-owned image callback routing and the complete
Core/platform Catalog also remain open.

Latest local gates: host Core build and 18/18 tests; iOS simulator XCTest
28/28 through `xcbeautify`; Android `:app:assembleDebug :app:lintDebug` and
Kotlin/generated-code checks; Web production build, browser tests, and
Electron DSL/A2UI tests; Swift strict formatting and both generators' `--check`
passed. No Android device was attached for this audit, so its prior API 35
instrumentation and shadow comparison were not rerun. There is no Java-era
same-device shadow baseline or Lynx pixel comparison. A strict whole-file
`.clang-format` check reports violations in edited C++ files; the checked-in
baseline of `core/component/property_catalog.cc` also fails that check, so
C++ format conformance needs a scoped cleanup before claiming a clean format
gate.

## Single-source component allowlist, 2026-09-30

The same TOML file now declares each built-in component's implementation
status and child capacity. The generator emits the Core component enum/table
and Web component metadata, replacing their separately maintained name lists.
It continues to emit Core property applicability and Swift/Kotlin/TypeScript
property projections. No component methods are declared or restricted by this
Catalog; expression functions and host commands retain separate boundaries.

This is a concrete removal of duplicate component lists, not completion of
the generic component extension path. Core's built-in content projection,
required-property/default rules, List expansion, Card structure, event
behavior, and platform custom registration still have specialized code.
Adding an ordinary component from TOML alone therefore remains unsupported.
Core host 18/18 and Web browser/Electron tests plus production build passed
after this change. iOS arm64 simulator Core was rebuilt and XCTest passed
28/28 through `xcbeautify`; Android arm64-v8a JNI was rebuilt and Gradle
assemble/lint plus the Kotlin-only gate passed. The generated C++ files pass
`.clang-format`, Swift strict lint passes, and an installed Core header
consumer compiles with the generated enum include. No Android device was
attached, so instrumentation and visual checks were not rerun. This change
does not alter drawing, and it supplies no new evidence of Lynx pixel parity.

## Ordinary platform components, 2026-09-30 correction

The later `support = "platform"` path supersedes the paragraph above that says an ordinary component cannot be added through TOML. The TOML source now generates the Core name/prop/children contract and typed Swift, Kotlin, and TypeScript projections. Core keeps one generic registered-platform-node path; each consumer still registers a platform factory. `CatalogBadge` covers a typed leaf and `CatalogContainer` covers a child-bearing container. Web keeps a custom component's React content in a separate portal mount so engine-owned child hosts survive updates. This is the intended ordinary-component extension mechanism, with the same JSON document input.

This does not turn the 11 A2UI Basic Catalog placeholders into implemented components. Built-in Text/Image/List/Card rules, intrinsic leaf measurement, input and scroll events, overlay lifecycles, and complete A2UI Basic Catalog mapping remain separate work. `List` and `Scroll` need shared engine primitives, while `Modal`, input, media, and choice components need their own platform implementations and in some cases lifecycle support. A platform component can use common press handling, but the Catalog does not enumerate methods or arbitrary event functions. Device compilation and the same-emulator Android shadow comparison verify the supported slice, not Lynx pixel equality.

## 2026-10-07: List window and Scroll closure

The previously outstanding List/Scroll engine slice now has targeted window reconciliation, bounded keyed cell retention, measured sizes and keyed viewport anchors, direction/viewport based next-frame preload, and a standalone Scroll component on all consumers. See `list-preload-design.md` for the current call chain, concrete Lynx source correspondence, fixtures, verification and deliberate limits; its dated current section supersedes the historical fixed-window/no-cache statements.

The boundaries remain: TOML/generator declares public inputs and typed platform fields; Core/TS template runtime owns validation and cell factories; ElementManager publishes identity/hierarchy mutations; mobile Yoga owns frames; Renderer transports ordered mutations and mounts views; List/Scroll own native or DOM viewport state, resources and scheduling. Common drawing stays in the shared painter. The new `ReplaceChildren` path accepts retained live Elements but keeps complete hierarchy validation and atomic publication. A window request does not rebuild the document or compare untouched props. Native resource teardown follows Core eviction, not wrapper recycle.

A real iOS fling regression exposed unconditional anchor restoration on ordinary windows: `setContentOffset` interrupted deceleration even if the dimensions were unchanged. Effective measured dimensions are now compared with prior measurements or estimates; only changed geometry/metadata restores an anchor, and identical offsets do not call the setter. This is independent of the XCTest dequeue/reentrancy exception fixed earlier. Neither a source analogy nor compilation proves Lynx-equivalent fling or drawing.

## 2026-10-08: type-only TS contract migration

The single `catalog/component-properties.toml` source has been replaced by
per-component `catalog/components/*.ts` declarations and reusable
`catalog/shared/*.ts` property interfaces. Pinned ts-gyb 0.12.3 plus thin
Mustache templates generate native component types; Web imports the original
TS declarations. Existing defaults, removal behavior, Core applicability,
child capability and update effects are implementation policy in
`tools/codegen/runtime_policy.py`. Python still generates decoding and routing
adapters, so native components consume the same typed values at the mutation
boundary. No render lifecycle, Core invalidation, or Yoga algorithm changed.

This preserves the separation represented by Lynx
`core/renderer/utils/prop_bundle_style_writer.cc`,
`platform/darwin/ios/lynx/ui/LynxUI.m` and
`platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/ui/LynxUI.java`:
property conversion precedes platform component setters. TemplateX retains
JSON document/mutation transport and does not adopt Lynx's CSS/JS frontend.
The generation format is TemplateX's build-time choice, not a claim that Lynx
uses ts-gyb.

Baseline comparison against d5f6f60 confirms all 22 component definitions and
43 existing property policies (including defaults/update/Core applicability)
are unchanged; generated Core files are identical. The new native type files
are separated from runtime adapters. List.items stays input-only. Public
native Catalog props preserve their names and fields. Source inventory/hash
checks retain npm-free native builds; full TS reparse and Swift formatting
require the generation toolchain. Supported declarations and rejected utility
inheritance are documented in `catalog/README.md`. Missing Flex properties and
placeholder component implementations remain separate work.

Verification: generator full/native checks, locked codegen npm install,
contract stale-input/output and unsupported-declaration regressions, strict
Swift formatting, Core 20/20, iOS 37/37 unit tests, Android API35 35/35 device
tests with assemble/lint/Kotlin-only, and Web build/existing browser interaction
suite passed. Standalone Web package export includes its catalog declarations.
These gates do not establish Lynx visual equivalence or add missing layout
semantics. iOS List UI regression passed 3/3: home Scroll/typed List initial cells, horizontal images/complex controls, and long-list scrolling in both directions. Contract generator regressions passed 7/7. No new pixel comparison against Lynx was performed.

## 2026-10-09: Global theme providers

The [theme design](theme-design.md) records Lynx style/text source correspondence and the intentional absence of CSS cascade. Host snapshots enter the existing expression dependency and resolved-property mutation path. Color-only updates retain layout; metric changes invalidate measurement. The provider lives in platform SDKs, not generated component type declarations or Core UI dependencies.

## 2026-10-09: initial native commit scheduling

The traced path is `Shell::Submit` (EngineActor validation/evaluation → owning PrepareRender task), LayoutActor/Yoga/text measurement → native Actor → UIOperationQueue → PaintingContext → C/Swift/JNI batch decoding → NativeRenderer component creation/property application/frame assignment. Previously UIOperationQueue sent even a fully prepared first mount through the host frame scheduler. iOS creates a CADisplayLink for that request; Android posts a Choreographer callback. This inserts a frame wait after layout is ready.

Reference: Lynx `core/shell/lynx_ui_operation_async_queue.cc::FlushOnTASMThread` collects completed operations and posts `FlushInterval` to the UI task runner; it does not require an additional animation-frame callback for every completed layout. TemplateX retains its smaller Actor/queue pipeline and never imports Lynx's UI waits/condition-variable strategy. The first pending commit now posts a normal asynchronous UI task; subsequent commits retain existing frame batching. Pending commits still merge FIFO before the task executes, stale IDs remain rejected, and shared closed state cancels queued delivery. No synchronous load, platform transport or native rendering behavior was introduced.

## 2026-10-12: display pruning, overlay positioning and opacity

See [display and overlay styles](display-and-overlay.md) for the end-to-end Lynx input/Element/layout/painting/platform trace and TemplateX correspondence. `display: none` now excludes a retained subtree from Yoga/browser layout, painting, hit testing and accessibility on Web/iOS/Android. State and subscriptions remain active; this is not structural destruction. The meal example uses a data-bound display expression on a generic absolute-positioned translucent View. Both background color alpha and independent subtree opacity remain available. Verification includes Core, browser, iOS native tests, Android instrumentation and visible hide/show interactions; platform limits are recorded in the focused document.


## TextField correction (2026-10-15)

TextField is now implemented through the shared typed contract, persistent value/
read-only state, target-only input event primitive, existing ordered property
mutations, and dedicated native/DOM input components. Editable geometry, native
font/color/alignment, TextWatcher/delegate suppression, and IME ownership follow
the local Lynx input paths. See [TextField](text-field.md) for exact source
correspondence, intentional single-line limits, and validation evidence. The
previous placeholder inventory is historical.


## CheckBox alignment (2026-10-15)

CheckBox now uses controlled checked/indeterminate state and target-only change
writeback, following Lynx UI Checkbox/Button ownership. Native controls and Web
SVG indicators consume generated typed props; common outer appearance stays in
existing painters. Round/square geometry uses shared normalized indicator paths. See [CheckBox](check-box.md) for public source correspondence,
intentional differences, and cross-platform verification.

## Native view flattening (2026-12-06)

Lynx marks layout-only candidates in `core/renderer/dom/fiber/view_element.cc`.
Its `core/renderer/dom/element_container.cc` walks layout-only descendants in
sibling order, computes coordinates in the painting parent's space and
reinserts children when an element gains a platform view. The resulting
operations reach `core/renderer/ui_wrapper/painting/ios/painting_context_darwin.mm`
and `core/renderer/ui_wrapper/painting/android/painting_context_android.cc`.

TemplateX evaluates the same distinction after Yoga has produced absolute
frames. The JSON runtime can both add and remove visual properties, so the
native batch compares the next platform hierarchy against the last drained
one in both directions. Scroll content roots and virtual list rows keep their
native identity. Group opacity, potential clipped shadows and out-of-bounds
descendants retain their enclosing view. Native List consumes gap for cell
spacing, and registered component factories still receive their raw styles.
Web continues to use DOM layout. The diagnostic snapshot retains the logical
tree and absolute Yoga frames.

The paint snapshot stores surviving nodes in preorder. Parent and sibling
indices support the same detach, reinsert and frame operations without copying
JSON IDs into intermediate ordered sets. Its ID lookup borrows from retained
immutable layout records. This preserves TemplateX's string IDs across batches
while using integers within each snapshot, corresponding to Lynx's integer
painting IDs. As in `core/renderer/dom/fiber/fiber_element.cc` and
`core/renderer/ui_wrapper/layout/layout_context.cc`, property changes and layout
updates remain distinct. UIKit accumulates property-specific dirty bits until
the end of the batch.

### Structured rich text

Lynx converts children to inline elements in `core/renderer/dom/fiber/text_element.cc`.
The Android shadow tree delegates measurement through `behavior/shadow/TextLayout.java`;
iOS publishes measured text layout to `ui/text/LynxUIText.m`. TemplateX stores inline
runs in one leaf because its JSON contract binds an ordered span array. Yoga measures
the resolved runs through the platform callback, and painting consumes the same runs
in a batched property mutation. Browser layout uses native inline DOM formatting.

### Divider, Switch and Slider

The reference path runs from `core/renderer/dom/fiber/fiber_element.cc` through
`core/renderer/ui_wrapper/layout/layout_node.cc` and
`core/renderer/ui_wrapper/painting/painting_context.cc` to the platform UI owners
(`platform/android/lynx_android/src/main/java/com/lynx/tasm/behavior/LynxUIOwner.java`
and `platform/darwin/ios/lynx/ui/LynxUIOwner.m`). TemplateX resolves divider dimensions in
Yoga and sends component property changes in the existing painting batch.
UIKit and Android controls own tracking and accessibility. Web uses HTML form controls
and CSS sizing because the browser runtime performs its own layout. A completed
slider gesture dispatches the template's target-only `changeEnd` listener.
