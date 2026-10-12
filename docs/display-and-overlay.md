# Display and overlay styles

Implemented on 2026-10-12. Reference checkout: Lynx `60e55bc5873216ca602773d9d66c80380dc065a0`.

## Contract

All visual components accept `style.display`: `"flex"` (default/removal) or `"none"`. Expressions are evaluated and validated before publishing a candidate state. Other strings, null and non-string results are rejected with transaction rollback. `flex` restores the component's normal rendering (including Text's internal line-clamp formatting); it does not turn Text into a generic container.

`none` excludes a subtree from normal layout/measurement, painting, hit testing and accessibility. Hidden nodes have zero Yoga frames and do not create flex gaps. Logical nodes, native views/DOM hosts, event handles and data subscriptions remain retained. Updates while hidden are still evaluated; showing the branch uses the latest data and preserves identity. No-op changes emit no changed properties through the existing normalized diff. Removing display restores normal participation.

This is layout/painting pruning, **not** document destruction, resource cancellation or suspension of expression subscriptions. It does not promise zero processing cost for hidden descendants: validation, expression updates and renderer property updates continue. Conditional omission/deletion is structural pruning; virtual Lists use a bounded materialized window. `visibility: hidden` would retain layout, while `opacity: 0` only changes painting opacity and is not a pruning contract. Visibility/content-visibility are not added by this change.

The meal sample uses only engine JSON:

```json
{"style":{"position":"absolute","top":5,"right":5,"bottom":5,"left":5,"backgroundColor":"#FFFFFFE6","display":"${data.expired ? 'flex' : 'none'}"}}
```

The background's alpha leaves child text opaque. `opacity` remains independently supported on a whole node subtree, with finite numeric values in [0,1], default/removal 1. Position accepts relative (default/removal) and absolute. Numeric offsets allow [-10000,10000]; removal resets an offset to undefined. Percent offsets, auto offsets, fixed/sticky and z-index are not introduced.

## Lynx source correspondence

- `core/renderer/css/parser/enum_handler.cc::ToDisplayType` and `computed_css_style.cc::SetDisplay`: input conversion and persistent computed style. Lynx accepts additional layout modes; TemplateX restricts input to the shared Flexbox capability.
- `core/renderer/dom/fiber/fiber_element.cc::ReplayChangedStyleSideEffect`: layout-affecting styles update the layout node and request layout. `UpdateLayoutInfo` copies geometry and display-none state into Element presentation state.
- `core/renderer/starlight/layout/layout_algorithm.cc::Initialize` skips `none` children. `layout_object.cc::HideLayoutObject` recursively clears geometry and invalidates measurement caches without deleting the logical tree.
- `core/renderer/dom/fragment/fragment.cc::DrawFull/Draw`: skip hidden contents, but still send an empty Begin/End display list to clear stale painting/event-target state. `fragment_unittest.cc::DisplayNoneEmitsEmptyDisplayListAndReconstructsExposure` covers hide/show reconstruction.
- Android `PaintingContext.java::updateLayout` → `LynxUIOwner.java::updateLayout` → `LynxBaseUI.java::setDisplayNone/getVisibility`; `hitTest` excludes invisible nodes. `UIShadowProxy.java` mirrors child visibility for shadow wrappers.
- iOS `core/renderer/ui_wrapper/painting/ios/painting_context_darwin.mm::UpdateLayout` ignores the display-none argument on that legacy bridge. The fragment painting path supplies empty display lists; `platform/darwin/ios/lynx/renderer/LynxDisplayListApplier.mm` clears prior content image views and layers before applying new content. Do not claim every Lynx iOS path uses UIView.hidden for display-none. `LynxUI.m`'s visibility property and hit testing separately consult hidden state.
- Position reference: enum parser → `ComputedCSSStyle::SetPosition` → Starlight `position_layout_utils.cc`, with absolute nodes separated from normal flow; resulting frames reach platform painting consumers.
- Opacity reference: number parser → `ComputedCSSStyle::SetOpacity` → platform painting property updates → iOS `LynxUI.m::setOpacity` (layer opacity/background manager), Android `LynxUI.java::setAlpha`. Lynx also uses opacity for flattening/stacking decisions. Its general numeric parser is not the same strict [0,1] JSON validator used here.

## TemplateX implementation

Types are authored in `catalog/shared/box.ts`; defaults/platform update effects are in `tools/codegen/runtime_policy.py`, followed by generated projections. Core validation and layout projection remain explicit. Display changes dirty layout and publish typed style mutations; Yoga receives `YGDisplayNone/Flex` and skips measurement through its native algorithm. Normalized logical data stays present.

Web `document_runtime.ts` validates display and rejects press dispatch from hidden ancestors. `react_renderer.tsx` preserves CSS display-none even on Text, whose internal text formatter also sets display. The browser owns layout/painting/accessibility pruning; DOM hosts remain mounted.

iOS `TXViewStyler` applies the typed display to `UIView.isHidden`; `TXShadowPainter` removes and suppresses sibling outer-shadow layers while hidden. Android `TXViewStyler` sets GONE/VISIBLE on the mount wrapper, covering both component content and its shadow. Neither platform decodes raw JSON style dictionaries during painting. Core press dispatch also rejects hidden target/ancestor paths; resource load/error events remain allowed.

TemplateX uses Yoga plus per-node native views rather than Lynx's fragment display-list renderer, so explicit native hiding is required even with zero geometry (especially for overflow and outer shadows). Full Lynx CSS modes, flattening and stacking-context machinery are outside this slice. iOS outer-shadow opacity follows the view's alpha, but separate sibling shadows are not a full compositing-group implementation.

`examples/shared/meal-pickup.json` is used by iOS/Android and displayed only through TemplateX. Its toggle Button is also JSON with a set action. Host image loaders accept a restricted local asset scheme for bundled demo images. Assets reuse the observed Hi product image, original QR canvas pixels and notice icon. The icon screenshot was JPEG bytes with a PNG suffix; it was converted to PNG before packaging, without generating new artwork. Expired historical QR pixels never become a real valid meal credential. Native text measurements/padding differ from browser CSS; this is not a pixel-equivalence claim.

## Verification

- `python3 tools/generate_component_properties.py --check` and Web Prettier check: pass.
- `cmake --build out/cmake/host --parallel 8`; `ctest --test-dir out/cmake/host --output-on-failure`: 23/23 pass. New display coverage verifies zero hidden measurements/geometry/gaps, node reuse, live hidden text, blocked press, invalid-input rollback and removal restoration.
- `npm test` in `examples/web`: pass, including browser CSS leaf/container hiding, no gaps, retained DOM, live data, hidden programmatic press rejection and restoration. Existing layout/list/image/event/theme checks also pass.
- Standalone demonstration site: backend tests 9/9 and AI/runtime tests 10/10 pass; lint and production build pass. The Web package is exported from the changed engine, rather than modifying vendored implementation source.
- `python3 tools/build_apple_xcframework.py`: device/simulator Core and UIKit archives, private Yoga symbols and public Swift interface checks pass. Build output uses xcsift.
- `xcodebuild test ... -only-testing:TemplateXDemoTests/NativeRendererTests` on simulator `C8BD0397-7204-4120-BF1C-AD06BFCB98A4` (iOS 26.5): 25/25 pass, including display/shadow/identity/hit-test restoration and independent color alpha/opacity. Initial run reported six build warnings; after correcting icon bytes, the subsequent build has zero warnings. Physical-device interaction was not tested.
- Android arm64 JNI build, `:app:assembleDebug`, `:templatex:lintDebug`: pass. API35 emulator: initial 42-test run passed 40 and exposed two incorrectly authored raw mutation fixtures (missing required `remove` flag). Those two fixtures were corrected; targeted rerun passed 2/2. No production workaround was added for malformed test input.
- Manual local Web and both mobile simulators: meal expired→available→expired works; hidden status disappears from accessibility output and returns. Screenshots: [mobile evidence](review/2026-10-12-meal-display/). Web evidence is in the independent site's `docs/review/2026-10-12-meal-display/`.
