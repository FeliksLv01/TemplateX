# Build and rendering migration

## Decisions

- TemplateX is an independent library. CMake replaces GN after equivalent builds pass.
- Mobile retains Yoga nodes; Web/Electron retain browser CSS layout.
- Follow the local Lynx baseline `60e55bc5873216ca602773d9d66c80380dc065a0`:
  Element/ElementManager, LayoutContext, PaintingContext, UI operation queues,
  and platform implementations. Read each counterpart and its callers before
  changing a runtime file.
- Do not add rendering revisions, acknowledgements, generations, replay or
  automatic remount protocols. Existing data revisions are not a new rendering
  protocol.
- Preserve the existing local Apple change and editor configuration. On
  2026-09-24 the user authorized a new branch and separate commits; no push was
  requested. Branch: `codex/templatex-incremental-rendering`.
- Logging decision (2026-09-23): use one unified Core logging entry and a
  host-provided callback for warn/error only. Register at initialization, invoke
  on the emitting thread, and require a thread-safe, non-blocking host callback.
  No callback means no output. Do not add platform SDK dependencies, multiple
  delegates/channels or a logging queue. Keep operation errors separate. Define
  callback ownership and shutdown rules before bridging it to platforms.
  Reference: Lynx base/include/log/logging_base.h and base/src/log/logging.cc.

## Ordered checklist

1. CMake dependency targets, Core modules, platform targets, tests and packaging.
   Status: migrated; tracked GN configuration and GN source-list generation
   removed after host/mobile/WASM builds passed. Old ignored build artifacts
   were not deleted. See validation below.
2. Core foundation: host-injected logging, then type-aware property comparison
   and existing state/binding integration. Wire warn/error to actual error paths;
   test absent callbacks, severity, concurrent emission and callback lifetime.
   Status: in progress. Core logging callback and Document error emission are
   implemented; platform registration and Yoga forwarding remain pending.
   Value/LayoutStyle comparison and equal-result layout suppression are wired
   into Document. StateStore/DependencyIndex integration remains pending.
3. Persistent Element ownership and structural updates, based on Lynx
   `core/renderer/dom/element.{h,cc}` and `element_manager.{h,cc}`.
   Status: not started.
4. Persistent Yoga layout, based on Lynx
   `core/renderer/ui_wrapper/layout/layout_context.{h,cc}` and `layout_node.{h,cc}`.
   Status: not started.
5. Painting operations and queue consumption, based on Lynx
   `core/renderer/ui_wrapper/painting/painting_context.{h,cc}` and
   `core/shell/lynx_ui_operation{,_async}_queue.{h,cc}`.
   Status: not started.
6. Platform renderer migration and removal of production JSON snapshot diffing.
   Expose the host logging registration through Swift/JNI/WASM with owned
   callback lifetimes; route Yoga warnings/errors through the Core entry during
   layout migration, without changing Yoga fatal termination behavior.
   Status: not started.

Implementation proceeds by file/dependency order. Each runtime unit requires its
actual caller and a behavior test; adding an unused declaration is not completion.
The production pipeline still uses Document snapshots; the changes below do not
claim persistent Elements, persistent Yoga or incremental painting completion.

## Validation and first Core changes (2026-09-23)

- CMake: host tests, ASan/UBSan, iOS simulator/device archives, Android arm64 JNI,
  Web WASM expression tests; iOS Demo build, Android assembleDebug and Web Vite
  build passed. Web/Electron Playwright DSL/A2UI regressions passed after migration.
- Installed Core and Expression targets linked and ran in the independent
  package consumer. Host dynamic C exports and private Yoga archive names passed.
  clangd checked a Core header and Apple source with zero errors.
- `core/base/logging.{h,cc}`: one optional host callback, no default platform
  writer; invocation outside the registration lock, retained in-flight captures,
  same-thread recursion suppressed. `testing/logging_test.cc` covers concurrent
  emission, unregistration, ownership and real Document errors. Host callbacks
  must not throw. This is currently a C++ API, not completed platform bridging.
- `core/value/value.h`, `core/component/component_node.h`,
  `core/document/document.cc`: compare typed values/styles instead of serializing
  state fields; equal normalized numeric styles do not invalidate layout.
  Dependency reads still refresh when results are equal. The property regression
  verifies no extra measurement and later branch-dependent invalidation.
  Lynx reference: CSSValue equality and Element::SetStyleInternal. TemplateX
  compares normalized values exactly; it does not copy CSSValue's epsilon into
  JSON data equality.
- Next files: `core/state/state_store.{h,cc}` and
  `core/binding/dependency_index.{h,cc}`, then their Document callers/tests.
  Do not add another parallel state or binding owner.

2026-09-24 checkpoint: after Core logging and equal-result comparison changes,
host CTest passed 8/8 and ASan/UBSan passed 7/7. iOS simulator archive and Android
arm64 JNI rebuilt successfully. The C ABI dynamic export allowlist is unchanged.
StateStore still has no production Document caller; DependencyIndex currently
matches exact paths only. Their integration needs candidate-state validation and
ancestor/descendant dependency tests, not merely replacing type names.
