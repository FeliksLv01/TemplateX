# Single-line TextField (2026-10-15)

## Document contract

`TextField` is an implemented leaf on iOS, Android and Web/Electron. It accepts
`props.value` (string, default empty), `placeholder` (string, default empty),
`disabled` and `readOnly` (booleans, default false). Removing a property restores
its default. CR/LF in a resolved value is rejected transactionally; this is a
single-line component. Native editing rejects/removes pasted CR/LF; browser text
inputs apply their native single-line sanitization.

```json
{
  "id": "name",
  "type": "TextField",
  "props": { "value": "${data.name}", "placeholder": "Name" },
  "style": { "height": 48, "padding": 12, "fontSize": 16, "border": "1 solid #879B91", "borderRadius": 8 },
  "events": { "input": { "action": "set", "params": { "name": "${event.payload.value}" } } }
}
```

The explicit input action provides state writeback; expressions are not reverse
assignments. `events.input` is target-only and evaluates params against the
current state snapshot. Payload contains `value`, `isComposing: false`, and UTF-16
`selectionStart`/`selectionEnd`. Unavailable selection is -1. Disabled, read-only,
hidden, removed and stale targets cannot dispatch an input action. The opaque
`inputAction` renderer field is generated internally and rejected in document
props. Input without a listener remains locally editable.

Supported text styles are fontSize, fontWeight, color, textAlign and letterSpacing.
Common box/background/border/radius/shadow styles use existing typed properties
and painters. There is no additional decorative input border or background.
Padding plus border widths define the editable rectangle. Native input text is
vertically centered. Default text is black; Web/Android placeholder is grey;
iOS retains the native placeholder appearance. Font defaults follow the existing
TemplateX contract (15, weight 400). This is not a pixel-equivalence claim.

## Lynx correspondence and ownership

Source baselines: local Lynx `60e55bc`, lynx-stack `3d73047`; TemplateX `bae061b`
plus the current uncommitted working tree.

| Responsibility | Lynx source | TemplateX implementation |
| --- | --- | --- |
| Resolved properties and invalidation | `core/renderer/dom/element.cc` (`SetProp`, `OnFinishUpdateProps`), property bundle and platform painting contexts | TS type declarations and generated typed adapters; `PropertyCatalog`, persistent `ElementData` and property-specific dirty scopes; existing batched mutations |
| iOS input lifecycle and event suppression | `platform/darwin/ios/lynx_xelement/input/LynxUIBaseInput.m`, `LynxUIInput.m` | `TextFieldComponent` owns typed configuration and lifecycle; `SingleLineInput` owns UITextField editing, delegate, selection, composition and suppression |
| iOS editable geometry and styling | `LynxUIInput.m` (`LynxTextFieldLite.textRectForBounds`, `editingRectForBounds`, `propsDidUpdate`), `LynxUIBaseInputShadowNode.m` | Native text/edit/placeholder rectangles inset by padding and border; font/color/alignment/kern applied at component boundary; shared painters retain appearance ownership |
| Android input lifecycle and styling | `platform/android/lynx_xelement/lynx_xelement_input/src/main/java/com/lynx/xelement/input/LynxUIBaseInput.kt`, `LynxUIInput.kt`, `LynxEditText.kt`, `LynxInputConnectionWrapper.kt` | `TextFieldComponent` and `SingleLineInput`; single-line EditText, horizontal scrolling, centered vertical gravity, no widget background/padding, typed text styling, TextWatcher and InputConnection composition completion |
| Native measurement | `LynxUIBaseInputShadowNode.m`, Android `LynxUIBaseInputShadowNode.kt` | Existing platform text-measure callback measures one font line; Yoga adds padding/border. Current input content does not resize the field. Explicit height is supported. |
| Web editing and composition | `lynx-stack/packages/web-platform/web-elements/src/elements/XInput/XInputEvents.ts`, `XInput.ts`, `x-input.css` | `WebTextField` owns input value, selection, native listeners and composition; React renderer owns stable host attachment, CSS styles and opaque-event wiring |
| Data writeback | `lynx-stack/packages/genui/a2ui/src/catalog/TextField/index.tsx` | Existing TemplateX expression and explicit `set` action; no Lynx JS runtime or new state store |

The renderer only connects input callbacks to existing event dispatch, checking
node identity and closed state. Components never decode raw JSON on each paint.
Closing/removing a node removes callbacks/listeners and releases native editing
resources.

## Editing semantics and intentional limits

Programmatic value updates do not emit input. Equal-value echoes do not reset
selection; older outstanding input echoes do not overwrite a newer edit. A bounded
64-value acknowledgement buffer covers pending native/DOM writeback without adding
a public revision protocol. Values differing from pending echoes are external
assignments; if they arrive during IME composition, the latest is applied at
composition end without emitting a synthetic input event. Echo detection is
value-based, so an external assignment identical to a pending edit is treated as
an acknowledgement.

This slice standardizes committed input events (no interim composing event),
following the Lynx Web composing suppression model. Lynx Android can expose
intermediate composition and Lynx iOS has configurable composing input; those
options are deliberately not exposed by this single-line contract. Neither
platform control's content is replaced during active composition.

Intrinsic height uses the existing shared text-measure service rather than adding
a second native measurement bridge. Intrinsic width is not a full clone of Lynx's
input shadow node; give the field a container-stretched or explicit width. Yoga
and browser font metrics can differ. Single-line content updates are paint-only;
font and geometry changes still invalidate measurement/layout as appropriate.

Multi-line input, keyboard variants/password, validation rules, length limits,
autofocus and focus/blur/confirm events are outside this slice. Basic Catalog
A2UI `value: {path: ...}` writeback mapping is not added by implementing the
TemplateX document component.

## Shared fixture and validation

`examples/shared/text-field.json` is available in both native demo lists and at
`examples/web/?text-field`. It exercises value mirroring, event counts, external
assignment, clearing, disabled/read-only toggles and common styles.

Core tests: `testing/text_field_test.cc`; iOS:
`NativeRendererTests.testTextFieldStateSyncAndInputLifecycle`; Android:
`NativeRendererTest.textFieldSynchronizesStateWithoutProgrammaticInputLoops`;
Web: `examples/web/text-field-test.mjs` (included in `npm test`). Runtime validation
results and remaining device coverage are recorded below after verification.

### Verified results

- Core: `cmake --build out/cmake/host` and `ctest --test-dir out/cmake/host --output-on-failure`: 25/25 passed after final generation. TextField value changes preserve Element identity and avoid layout requests.
- Codegen: full and native fingerprint checks passed; `npm test --prefix tools/codegen`: 7/7 passed. A generated `value` field now qualifies its Swift/Kotlin assignment to avoid shadowing the mutation parameter.
- Web: full `npm test` regression plus TextField tests passed; production build and Prettier check passed. Synthetic composition covers commit deduplication and deferred external updates; direct editing-buffer tests cover earlier/equal echoes, selection retention and disposal. Build retains the existing Vite large-chunk advisory.
- iOS: device/simulator binary SDK export and interface checks passed. Xcode simulator test on iPhone 18 Pro / iOS 27.0: TextField lifecycle test 1/1 passed (three build warnings). Swift-format lint passed. Actual UI typing through the installed Chinese Pinyin IME kept the mirror/count unchanged while `zhongwen` was marked; selecting 中文 updated the mirror and added exactly one input event. External assignment preserved the event count.
- Android: API 35 arm64 emulator build and library lint passed. Targeted instrumentation test passed, including `setComposingText` / `commitText` / `finishComposingText`, state mirroring, programmatic suppression, defaults, disabled state and teardown. Actual UI typing, external assignment and disabled state were inspected. Initial runs exposed a fixture concat error and missing disabled-update routing; both were corrected before the final pass. A later device-property timeout recovered and the final test completed successfully.
- Screenshots: `out/evidence/text-field-web.png`, `text-field-ios.png`, `text-field-android.png`; simulator/emulator evidence, no pixel-diff claim. The Android screenshot predates a demo-footer copy correction, with the same input component.

Remaining coverage: physical devices, additional keyboards/IME variants, disable or
read-only transitions during active composition, and keyboard-occlusion behavior
are not exhaustively tested. This component does not claim full Lynx input API
or complete A2UI Basic Catalog conformance. No commit, push or deployment.
