# TemplateX development contract

This guide defines how to change the library. It applies to Core, the C/Swift/JNI/WASM boundaries, platform renderers, generated code, tests, and examples. `AGENTS.md` contains the short repository rules; this file gives the working procedure. Current gaps are identified explicitly below.

## Product and runtime boundaries

- The public template input remains versioned JSON with separate `props`, `style`, and `events`. TypeScript type declarations are a build-time contract, not a new template format. CARD and A2UI are adapters/uses of the general engine.
- Keep Core independent of UIKit, Android Views, DOM, network loaders, and host business state. Core owns validation, expression evaluation, state, Element identity and invalidation, layout operations, event semantics, and ordered mutation batches. It must not select native widgets.
- Platform code owns view creation, resource loading, component content, shared appearance, accessibility, interaction attachment, and teardown. A Renderer owns batch ordering, node identity, hierarchy and frame assignment. Component behavior belongs in its platform component, not in a Renderer-wide type switch.
- Use Lynx's local checkout as the reference for comparable layers. Trace input conversion, Element state, layout, painting operations, and the platform consumer before changing a rendering concern. Record source paths and any intentional semantic difference. TemplateX does not import Lynx's JavaScript runtime or CSS cascade.
- Mobile compiles the pinned Yoga version. Web/Electron use a TypeScript template runtime and browser CSS Flexbox; the default demo has no WASM dependency. Keep the public JSON layout semantics consistent through mapping and shared fixtures, and document differences in text measurement, defaults, rounding, and frames. Pixel-identical layout is not a contract.

## Ownership of component definitions

`catalog/components/*.ts` owns component type declarations; `catalog/shared/*.ts` owns reusable props/style fields. Keep the contract limited to types: no defaults, effects, methods, executable configuration, or rendering behavior. The pinned ts-gyb parser and templates in `tools/codegen` generate Swift/Kotlin structs/data classes. Web imports the TypeScript declarations directly. The `Generated*Properties` names preserve existing resolved-property APIs; they describe values at the renderer boundary, not every raw JSON input shape.

Implementation policy in `tools/codegen/runtime_policy.py` owns the component allowlist/status, child capability, field applicability, defaults, and update effects. The Python generator combines this policy with the generated type model to emit Core tables, platform decoding/update adapters, and Web selectors. This model is a checked-in generated cache, not an authored JSON contract. New component behavior still requires registration and implementation; declaring a type does not implement a component.

Install `tools/codegen` and `examples/web` dependencies, then run `python3 tools/generate_component_properties.py` and its `--check` gate. Full generation/check uses Node and Xcode swift-format for deterministic Swift output. Core/iOS/Android use `--check --native-check` without npm: it validates the contract inventory, input/output hashes, and adapter generation. The full gate reparses TS through ts-gyb. Generated outputs must never be edited directly. See `catalog/README.md` for supported declaration forms and extension limits.

List declares `props.items` as an input-only array and `template`/`cells` as node fields in the type declaration and implementation policy respectively. The generator provides Core/Web input applicability and field ownership; Core/Web still validate row keys, type dispatch, component parameters, window limits, and expression results because those rules depend on the current template input and runtime state. Input-only inputs are consumed before native mutation batches and are intentionally absent from Swift/Kotlin render-property projections. The mobile renderers receive typed `listItems` metadata plus generated `orientation` and common appearance fields; they never receive the original `items` array or `cells` declarations. Adding another structural node field requires a generator extension and a Core/Web consumer, not a platform View property.

Scroll declares a single content child and a generated vertical/horizontal orientation. List components own measured sizes, keyed viewport anchors, adaptive windows and native preload. Window movement uses targeted child reconciliation with a bounded available-cell pool; it must not reparse or rebuild template input. Wrapper recycling detaches content; pool eviction owns resource teardown. See `docs/list-preload-design.md` for contracts, source correspondence and verified limits.

A property declared for Core must have a matching `PropertyId` in `core/component/property_catalog.h`. A platform-only field must set `core: False` in implementation policy; use this only for component content fields or internal transport fields such as a retained resource event handle. `coreCustom: True` on a group preserves that group's generic Core support for registered custom components. The generator rejects missing Core IDs. Core value validation, layout projection, and event behavior are still handwritten. An implementation policy entry with `support: "platform"` follows the generic Core node path after each platform registers its implementation by name.

For a built-in property change:

1. State the JSON shape, default/removal behavior, legal values, update scope, and component applicability. Add a shared JSON fixture for visible behavior.
2. Edit the component/shared TS declarations and matching implementation policy, then regenerate. Add or change Core validation and layout projection as needed. Keep JSON shapes and defaults consistent; Core validates template input, while platform projections consume the resulting validated mutations.
3. Decode known values at the mutation boundary. Platform components and painters consume typed state; do not repeatedly read string-keyed `props` or `style` during rendering. Keep raw JSON only at the public input/transport boundary and for registered custom component input.
4. Route changes according to their effect: structure, measure/layout, component content, appearance, interaction, or a documented combination. A border width/style change, for example, updates both appearance and text/image content insets.
5. Test initial creation, update, removal/default restoration, invalid input rollback, unchanged-value suppression, teardown, and all consuming platforms. Run device/simulator visual checks for drawing changes.

For an ordinary platform component, define a Catalog entry and cross-platform semantics first, then register platform implementations by name. The generated manifest validates its primitive props and child capability; common style, layout, appearance, and press behavior use the generic Core node path without a new Core type switch. A leaf still needs an explicit height or aspect ratio until intrinsic measurement is generalized. List, Scroll, overlay presentation, input lifecycle, and resource events require shared engine primitives beyond this ordinary path. New Core code is justified for such primitives, not for a component's native painting. Dynamic custom registration remains a separate JSON boundary.

## Update and lifecycle rules

- Validate an entire candidate state and its expression results before publication. Events evaluate their parameters against one current state snapshot at dispatch; retries keep the frozen parameters.
- Preserve Element and platform view identity when ID/type and ownership permit. Separate paint, measure, layout, structure, and event invalidation. Yoga receives changed layout inputs; a paint-only update must not force layout.
- Send owned, ordered mutations in batches across language boundaries. Do not replace production updates with full diagnostic snapshots or add a per-property JNI/Swift call path.
- Close is terminal. Cancel or ignore stale async resource results, release native resources, and allow queued teardown to finish. C++ exceptions must not cross C, Swift, JNI, WASM, or Yoga callback boundaries. A compilation success is not a lifecycle or crash-recovery test.
- The host owns network/image loaders, transport, authorization, logging policy, and UI error presentation. Core reports errors; platform consumers stop a failed batch according to their documented boundary.

## Code and format

Public API ownership and platform naming are defined in [public-api.md](docs/public-api.md). Native public types use TX-prefixed filenames; Web uses module-scoped names without a TX prefix. Match source filenames to their primary owner, keep internal assembly out of package exports, and preserve language conventions and deliberate platform differences.

- C++: C++20, RAII, explicit ownership, direct CMake target dependencies, and repository `.clang-format`. Keep modules in separate `CMakeLists.txt` targets.
- Swift: UIKit with Swift/C++ interop; use repository `.swift-format` through Xcode's `swift-format`. New files have no file-header comment. Prefer `lazy var` configuration closures for UI properties. Keep SceneDelegate as window owner.
- Android: first-party app/library/tests are Kotlin only. The Gradle `checkKotlinOnly` task is a build gate. JNI C++ and third-party generated sources are outside that check. Native entry points belong to the library TXTemplateEngine.
- Web/Electron: the TypeScript runtime produces mutations consumed by React. Regenerate the TypeScript parser from the shared ANTLR grammar, and use the same TS component type declarations used to generate mobile types. Install `tools/codegen` and `examples/web` dependencies before running the component generator; it uses the pinned Prettier to format generated TypeScript deterministically. Run `npm run format` for touched TypeScript and `npm run format:check` before build/test. Keep DOM host identity stable and avoid resetting all CSS for event-only updates. Electron uses the same renderer, not a second component implementation.
- Commit messages, when a commit is requested, use English `feat/fix/chore/refactor(scope): ...`. This is a standalone repository; no monorepo prefix. Never clean or overwrite unrelated working-tree changes.

## Verification gate

This repository is public. Review example assets and source provenance before staging: use synthetic or explicitly redistributable fixtures, and exclude private host integration code, business screenshots, extracted company resources, private endpoints and machine-specific paths. A successful dependency or credential scan does not establish permission to redistribute an asset.

Run only the gates affected by the change while iterating; before calling a cross-platform component slice complete, run all relevant consumers. Record the exact command, pass/fail, device/OS, and unverified behavior. A build is evidence of compilation, not evidence of Lynx visual equivalence.

| Area | Gate |
| --- | --- |
| Generated contract | `npm ci --prefix tools/codegen` and `npm ci --prefix examples/web`, then `python3 tools/generate_component_properties.py --check`; native builds use `--check --native-check`. |
| Core | `cmake --build out/cmake/host` and `ctest --test-dir out/cmake/host --output-on-failure` |
| C++ format | Format edited C++ with `.clang-format`; check generated C++ output too. |
| iOS | `xcrun swift-format lint --strict --configuration .swift-format platform/apple/swift/*.swift`; regenerate `examples/ios` with `xcodegen generate`; run `xcodebuild test` for an available simulator with `set -o pipefail` and pipe its output through `xcsift -f toon -w`. Rebuild the iOS Core archive first if Core changed. |
| Android | Build the matching JNI artifact after Core changes; run `:app:assembleDebug :templatex:lintDebug :app:connectedDebugAndroidTest`. Gradle includes generated-code and Kotlin-only checks. |
| Web/Electron | Run `npm ci --prefix platform/web` and `npm ci --prefix examples/web`; generated parser and property checks run before build/test. From `examples/web`, start `npm run web`, then run `npm test` and `npm run build`. Run the Electron test when host behavior changes. |
| Drawing and interaction | Use the same fixture on the affected platforms; capture simulator/emulator output and compare with a valid baseline. Do not infer pixel equality from a passing build or from different platform screenshot dimensions. |

For public C ABI, dependency, or packaging changes, also run the exported-symbol, private-Yoga-symbol, sanitizer/lifecycle, and package-consumer gates described in `README.md` and `cmake/README.md`. Do not run broad optional gates repeatedly after the relevant risk has been checked.

## Evidence required for a component change

Describe the user-facing JSON behavior; catalog and generated outputs; Core validation and dirty scope; mutation shape; platform ownership; Lynx source path and intentional differences; tests on each consumer; visual evidence for drawing; and remaining unverified differences. Update `docs/lynx-layering-audit.md` or the relevant focused document when an implementation or gap changes. Keep historical claims as history and add dated corrections when later checks change the result.
