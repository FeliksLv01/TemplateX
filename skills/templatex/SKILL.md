---
name: templatex
description: Author, compile, integrate, and verify TemplateX cross-platform dynamic UI templates (JSON / .txb binary), expressions, action chains, O(1) virtual lists, and iOS/Android/Web SDKs. Use whenever creating or editing TemplateX templates, adding components/actions, compiling .txb binaries, or integrating TemplateView / TemplatePrefetcher.
---

# TemplateX Agent Skill

Use this skill when working with **TemplateX** templates, `.txb` binaries, C++ Core, or iOS/Android/Web integrations.

## 1. Template JSON Structure

A TemplateX document has `template` (immutable structure + bindings) and `data` (runtime business state):

```json
{
  "template": {
    "components": {
      "FeedCard": {
        "props": { "title": "string", "jumpUrl": "string" },
        "root": {
          "id": "card",
          "type": "Column",
          "style": { "padding": 12, "backgroundColor": "#FFFFFF", "borderRadius": 8 },
          "events": {
            "press": {
              "actions": [
                { "type": "setState", "params": { "lastClicked": "${item.key}" } },
                { "type": "openUrl", "params": { "url": "${props.jumpUrl}" } }
              ]
            },
            "longPress": {
              "actions": [
                { "type": "showMenu", "params": { "key": "${item.key}" } }
              ]
            }
          },
          "children": [
            { "id": "title", "type": "Text", "props": { "text": "${props.title}" }, "style": { "fontSize": 16, "fontWeight": 600 } }
          ]
        }
      }
    },
    "root": {
      "id": "feed",
      "type": "List",
      "style": { "height": 600 },
      "props": { "items": "${data.rows}" },
      "cells": {
        "card": {
          "component": "FeedCard",
          "props": { "title": "${item.title}", "jumpUrl": "${item.jumpUrl}" }
        }
      }
    }
  },
  "data": {
    "rows": [
      { "key": "k0", "type": "card", "title": "Hello", "jumpUrl": "https://example.com" }
    ]
  }
}
```

### 15 Implemented Built-in Components (Use ONLY These Unless Registered via `registerComponent`)
- **Containers**: `View`, `Row`, `Column`, `Card`, `Scroll`, `List`
- Use `RichText.props.spans` for mixed inline text and images. Each run uses `type: "text"` with `text`, or `type: "image"` with `url`, `width`, and `height`. A run can carry a string `action`. See `examples/shared/rich-text.json`.
- **Leaves / Controls**: `Text`, `RichText`, `Image`, `Button`, `CheckBox`, `TextField`, `Divider`, `Switch`, `Slider`
- Bind `Switch.change` to `event.payload.checked`. Bind `Slider.change` and `Slider.changeEnd` to `event.payload.value` for live and finished values. See `examples/shared/controls.json`.
- **Do NOT use placeholder types** (`Icon`, `Tabs`, `Modal`, `ChoicePicker`, `DateTimeInput`, `Video`, `AudioPlayer`) unless the host explicitly registers a custom component for them.

### Key Rules for Templates
1. **Virtual Lists (`List` + `cells`)**:
   - Every row object in `data.<itemsField>` MUST have a unique non-empty string `"key"` and a `"type"` matching a key in `cells`.
   - Prefer `applyListEdit` (`{"field":"rows","replace":{...}}` or `{"field":"rows","insert":{...},"before":"k0"}`) for single-row mutations — it runs in O(1) without cloning the whole array.
2. **View Flattening**:
   - Pure layout `View`/`Row`/`Column` containers without background/border/radius/shadow/events/clip-overflow are automatically flattened in C++ (no extra native `UIView`/`View`). Do not manually avoid nesting containers for readability when they carry no visual properties.
3. **Partial Refresh**:
   - `updateData` only recomputes affected bindings via `DependencyIndex` and preserves existing native `View` instances in place (images do not flicker when unrelated fields update).

## 2. Expression Rules (`TemplateXExpression`)

- Syntax: `${...}` inside string values (see `core/expression/TemplateXExpression.g4`).
- Available roots: `data`, `props` (inside reusable components), `item` & `index` (inside `List` cells), `theme` (host theme tokens), `event` (`type`, `payload`, `target`, `currentTarget`, `phase` inside event params/conditions).
- **Important Grammar Rule**: Do NOT mix `??` with `&&` or `||` without parentheses (e.g., write `(a || b) ?? c`, not `a || b ?? c`).
- Keep expressions pure and within default compile/eval budgets.

## 3. Events & Action Chains

- Supported events: `press`, `longPress` (lazy-mounted), `input`, `change`, `load`, `error`.
- Prefer `actions: [...]` chains:
  - Built-in `setState`: merges `params` into `StateStore`; immediately visible to subsequent actions in the same chain.
  - Built-in `editList`: performs O(1) keyed row replace/insert.
  - Optional `when: "${...}"`: skips step when false.
  - Any other `type` (e.g., `openUrl`, `track`, `toast`, or custom host capability): evaluated at trigger time and delivered in order on the main thread via `TemplateView.onAction` / `registerActionHandler`.

## 4. Binary Templates (`.txb`) & Async Prefetch

- **Offline compile**:
  ```bash
  cmake --build --preset host --target templatex_compiler
  ./out/cmake/host/tools/compiler/templatex_compiler input.json output.txb
  ```
- **iOS**:
  - Prefetch off main thread before mount: `TemplatePrefetcher.prefetch(key:json:width:)` or `prefetchBinary(key:binary:data:width:)` (batch cap 20, LRU 20).
  - Mount: `view.loadTemplate(json, prefetchKey: key)` or `view.loadBinaryTemplate(txbData, data: dataJSON, prefetchKey: key)`.
- **Android**:
  - Prefetch: `TemplatePrefetcher.prefetch(key, json, width)` or `prefetchBinary(...)`.
  - Mount: `view.loadTemplate(json, prefetchKey)` or `view.loadBinaryTemplate(txbBytes, dataJson, prefetchKey)`.

## 5. Verification Gates (When Modifying TemplateX Repo)

1. **C++ formatting (Google style)**:
   ```bash
   xcrun clang-format --dry-run --Werror $(git ls-files '*.h' '*.cc' | grep -v '^third_party/')
   ```
2. **Contract & Core tests**:
   ```bash
   python3 tools/generate_component_properties.py --check --native-check
   cmake --preset host && cmake --build --preset host --parallel && ctest --preset host --output-on-failure
   cmake --preset sanitize && cmake --build --preset sanitize --parallel && ctest --preset sanitize --output-on-failure
   python3 tools/check_exported_symbols.py out/cmake/host/lib/libTemplateX.dylib
   python3 tools/check_yoga_symbols.py out/cmake/host/lib/libTemplateX.a
   ```
3. **iOS**: rebuild XCFramework if Core changed, then run `xcodebuild test ... | xcsift -f toon -w`.
4. **Android**: rebuild arm64 JNI if Core changed, then run `:templatex:testDebugUnitTest :templatex:lintDebug :app:assembleDebug` (includes `checkKotlinOnly`).
