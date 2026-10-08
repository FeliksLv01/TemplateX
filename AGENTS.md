# TemplateX contributor instructions

- Follow `CONTRIBUTING.md` for the complete development contract, ownership boundaries, component extension procedure, and verification gates.

- Write repository documentation in English. Answer the workspace owner in Chinese unless asked otherwise.
- TemplateX is a general JSON DSL engine. Core and platform APIs use document, template, node, and runtime terminology; card is only the example application.
- Use CMake + Ninja. Keep modules in separate `CMakeLists.txt` targets and depend only on direct dependencies.
- Use C++20, RAII, explicit ownership, and typed component/property definitions. Do not allow C++ exceptions across C, Swift, JNI, or WASM boundaries.
- Core code must not own UIKit, Android View, DOM, network credentials, or host business objects.
- Mobile uses the pinned native Yoga version. Web/Electron use the TypeScript document and expression runtime plus browser CSS Flexbox; the default demo does not load WASM. Keep the supported JSON style semantics aligned through shared fixtures and record platform measurement/layout differences; do not claim pixel-identical frames.
- Define component types in `catalog/components/*.ts` and reusable fields in `catalog/shared/*.ts`. These declarations contain types only. `tools/codegen` uses pinned ts-gyb and thin templates to generate Swift/Kotlin types; Web imports the TS declarations. Defaults, applicability, child capability, and update effects belong to `tools/codegen/runtime_policy.py`, not to the type contract. Run `npm ci --prefix tools/codegen` and `npm ci --prefix examples/web`, then `python3 tools/generate_component_properties.py`. Native build checks use `--check --native-check` without npm and verify checked-in input/output hashes. Do not edit generated outputs. Core layout/measurement and special component semantics remain explicit implementations.
- iOS uses Swift + UIKit and Swift/C++ interoperability. SceneDelegate owns the window. New Swift files have no file-header comments; prefer lazy properties with configuration closures for UI objects. Format Swift with Xcode's `swift-format` using the repository `.swift-format` configuration (120-column line length, 4-space indentation).
- Web TypeScript uses repository `.prettierrc.json`. Run `npm run format` and `npm run format:check` from `examples/web`; build/test gates check both handwritten and contract-generated TypeScript.
- Android first-party app, library, and test sources use Kotlin only; do not add Java source files. JNI C++ and third-party/generated code are outside this rule. Native methods belong to the platform library Runtime, not to the demo Activity.
- Scheduling follows Lynx Shell/Actor/TaskRunner layering without a JS thread on mobile. Web/Electron runs the TypeScript runtime on the browser event loop. Teardown tasks must still run after close.
- Prefer batched platform calls over per-node or per-property language-boundary calls.

## Lynx implementation reference

- Treat the checked-out `../Lynx-A2UI/lynx` source as the primary implementation reference for engine and renderer work. Before designing or changing a subsystem, trace the corresponding Lynx path end to end: input and property conversion, Element state and dirty flags, layout, painting operations, and the iOS/Android/Web platform consumer. Do not infer behavior from an API name or one platform file alone.
- Follow Lynx's separation of responsibilities where the same concern exists: typed properties at the platform boundary, persistent component state, property-specific invalidation, distinct layout and painting updates, batched UI operations, and component-specific rendering. Do not make native components repeatedly decode generic string-keyed `props`/`style` dictionaries during rendering or introduce a catch-all resolved snapshot as their update interface.
- For shared visual capabilities such as border, radius, shadow, clipping, and interaction, inspect and align the complete Lynx rendering path and check behavior on all supported platforms before adding platform-specific shortcuts. Keep component-only behavior in the component implementation.
- Record the relevant Lynx source paths and any intentional difference in the change description. A difference needs a concrete reason tied to TemplateX's JSON input, supported capability set, or platform constraints; convenience alone is not a reason to invent a different rendering model. Do not import Lynx's JS runtime or unrelated features just to mirror its structure.
- Do not commit without a request. This is a standalone repository: commit messages use English `feat/fix/chore/refactor(scope): ...`, for example `feat(apple): ...`; do not prefix scopes with `templatex.`.
