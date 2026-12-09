# CheckBox: controlled state and geometric indicators (2026-10-15)

## Contract

`CheckBox` is a leaf component on iOS, Android and Web. Its typed props are
`checked` (false), `indeterminate` (false), `disabled` (false), `shape`
(`circle`, also accepts `square`) and `description` (empty). The internally
transported `changeAction` is never accepted in document props. Default layout
is 20 by 20 units; a 44 by 44 outer frame provides a larger tap target while
keeping the indicator centered at 20 units. Padding and common border widths
inset the indicator rectangle; smaller content boxes scale the indicator down.

```json
{
  "id": "agree",
  "type": "CheckBox",
  "props": { "checked": "${data.agree}", "shape": "square", "description": "Agree" },
  "style": { "width": 44, "height": 44, "checkedColor": "${theme.color.primaryDefault}" },
  "events": { "change": { "action": "set", "params": { "agree": "${event.payload.checked}" } } }
}
```

The platform control is controlled by resolved props, following Lynx UI's
`checked` branch: activation requests a new value; the document action commits
state and the existing batch pipeline repaints. Programmatic assignments never
emit change. There is no implicit reverse assignment or uncontrolled local store.
Without a change action the component displays its supplied state.

`change` is target-only, with boolean `event.payload.checked` and
`event.payload.indeterminate` (false for a user activation). Activating half state
requests checked=true. To clear half state, bind `indeterminate` and write back
both payload fields. Disabled, hidden and stale targets reject change dispatch.
The payload checked value is required to be boolean. Event params evaluate against
one current state snapshot and invalid expression results roll back the transaction.
Unlike generic visual nodes, CheckBox exposes change rather than a second press
action; its activation does not also dispatch ancestor press listeners. Labels
remain explicit Row/Text composition, rather than being measured inside the leaf.

The indicator's component styles are `checkedColor` (#3077F1),
`uncheckedBorderColor` (#CCCCCC), `checkmarkColor` (#FFFFFF), and
`disabledFillColor` (#F2F2F2). They accept empty or #RRGGBB/#RRGGBBAA strings and
expressions, including injected theme colors. Empty values render the defaults;
removal restores defaults. Common background, border, radius, shadow and opacity
still describe the outer host and use the existing common painters.
Checked/half/shape/color changes are paint-only and preserve node identity and
layout. Geometry changes use existing layout invalidation. Boolean props reject
string substitutes and shape rejects unknown values.

## Source correspondence

Reference baselines: TemplateX `bae061b` plus existing work tree; Lynx `60e55bc`,
lynx-stack `3d73047`.

- Lynx UI `packages/lynx-ui-checkbox/src/Checkbox.tsx` supplies controlled checked
  semantics, disabled activation gating and half-to-checked behavior;
  `CheckboxIndicator.tsx` separates state from indicator appearance. The
  `lynx-ui-button/src/Button.tsx` layer owns tap activation and disabled state.
  This is a headless TS composition, not an existing C++/native checkbox widget.
- `lynx-stack/packages/genui/a2ui/src/catalog/CheckBox/index.tsx` uses a boolean
  value and surface data writeback. TemplateX uses explicit checked/change fields;
  this does not implement Basic Catalog value-path mapping.
- Lynx Core `core/renderer/dom/element.cc`, property bundles and platform painting
  contexts remain the model for persistent state, property-specific invalidation,
  ordered painting operations and platform ownership. TemplateX keeps validated
  checked/indeterminate/shape/colors in ElementData, uses generated typed boundary
  properties and existing ordered mutation batches, and keeps geometry outside
  Core. A target-only boolean change event is the shared engine primitive.
- Indicators use normalized filled checkmark paths, a circular or rounded-square outline, and a centered half-state bar. Geometry is shared across native paths and browser SVG; hosts can override the color styles.

## Ownership and behavior

`CheckBoxComponent` configures the native control from generated typed props. The
control owns drawing and platform activation/accessibility. Renderer callbacks
only route to the current event handle after identity/closed checks. Release
clears callbacks. `NodeInteraction` preserves CheckBox's own activation and
prevents surrounding generic press gestures from also consuming the same tap.

Web uses a stable button host with role=checkbox, aria-checked=true/false/mixed,
aria-label and native disabled state; Space/Enter use native button activation.
`WebCheckBox` owns its SVG and activation listener. SVG stroke/fill are explicitly
isolated from host-wide icon styles, so a global svg stroke rule cannot expand
the checkmark into a solid square. iOS exposes selected/disabled traits and a
half-state accessibility value; Android exposes a checkable node and state
content (half stateDescription on API 30+). The indicator does not animate or
apply a separate pressed color; these are explicit component choices.

## Shared demo and validation

`examples/shared/check-box.json` covers round and square unchecked/checked/half,
all disabled variants, explicit writeback, external all-select and disabled
updates. It is in both native demo lists, the Web demo `?check-box`, and the
Playground `?sample=check-box#/demo`. All demos consume the actual component.

- Core: check_box_test covers initial defaults, change, half clearing, state and
  color updates without layout, invalid boolean/shape/color/payload rollback,
  disabled rejection, removal/defaults, stale handles and unsupported press.
- iOS: NativeRendererTests.testCheckBoxControlledChangeAndShapes covers
  change, external assignment without extra event, half clearing, disabled state,
  identity and teardown.
- Android: NativeRendererTest.checkBoxControlledChangeHalfStateAndDisabled covers
  the corresponding lifecycle and checkable accessibility state. The standalone
  test initializes the same Example theme provider as the demo before loading its
  theme-bound fixture.
- Web: check-box-test.mjs is part of npm test and covers shape geometry, keyboard
  activation, half state, writeback, programmatic suppression, disabled state and
  host SVG style interference. Playground runtime and browser checks cover the
  bundled package, sample selection, reset and TextField regression.

Exact results are appended after the final device checks. This work does not
claim pixel-identical layout across Yoga and CSS, full Lynx Checkbox API support,
physical-device verification, or automatic A2UI value.path writeback. Existing
uncommitted work is preserved; no commit/push/deployment is part of this task.

### Final verification results

- Core host build and ctest: 26/26 passed. Codegen tests: 7/7 passed; full/native generated checks and Swift-format lint passed. The generator now wraps long scalar assignments rather than emitting an overlong Swift line.
- iOS device/simulator binary SDK export and interface checks passed. iPhone 18 Pro / iOS 27.0 simulator: CheckBox lifecycle test 1/1 passed. Xcode reported six warnings; zero compile/test errors. Actual tap updated circle selection and incremented the event count exactly once. All round/square selected, half and disabled drawings were visually inspected.
- Android API35 arm64: JNI build, app build and library lint passed. Gradle connected-test discovery twice returned unknown API level despite adb reporting 35. The same assembled app/test APKs were installed and the AndroidJUnitRunner was invoked directly with `am instrument -w -e class com.templatex.demo.NativeRendererTest#checkBoxControlledChangeHalfStateAndDisabled com.templatex.demo.test/androidx.test.runner.AndroidJUnitRunner`: OK (1 test). Initial isolated test needed explicit Example theme initialization; this was added before the final pass. Actual tap, accessibility state, state mirror and all indicator variants were inspected on the emulator.
- Web: full existing regression plus TextField and CheckBox tests passed. Production build passed with the existing large-chunk advisory. Host SVG stroke interference was found by inspecting the Playground screenshot, then corrected and regression-tested.
- Playground: standalone runtime re-export, runtime tests, lint and full production build passed; browser checks cover CheckBox sample/deep link, selection, half clearing, external updates without change events, disabled rejection, reset, retained TextField operation and SVG styles. Local preview remains on port 5175.
- Evidence: `out/evidence/check-box-ios.png`, `check-box-android.png`, `check-box-web.png`; Playground `docs/review/2026-10-15-check-box/playground.png`. Screenshots were visually inspected; no cross-platform pixel-diff or physical-device claim.
