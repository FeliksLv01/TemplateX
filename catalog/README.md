# Component type contracts

The public document remains JSON. Type contracts are split TypeScript declarations:

- `components/*.ts`: one component per file, composing shared interfaces.
- `shared/*.ts`: reusable props/style fields and numeric/structured aliases.
- `shared/listInput.ts`: input-only List input (`items`); `listRender.ts` owns renderer orientation.
- `../tools/codegen/runtime_policy.py`: implementation metadata such as defaults, update effects, child capability, and Core applicability. These are not type declarations.

Web imports the declarations directly. Pinned ts-gyb 0.12.3 parses them and the thin Mustache templates generate `GeneratedComponentTypes.swift` and `GeneratedComponentTypes.kt`. Python generates the existing decoding/default/update adapters and Core support tables from the type model plus implementation policy. Painters continue consuming typed values; JSON is decoded at the mutation boundary.

When a JSON field has different types or defaults across components, `SCOPED_FIELDS` in the runtime policy gives each affected shared interface its own storage slot. For example, the generated node adapter stores numeric `Slider.value` separately from string `TextField.value`. Both component declarations and mutation batches retain the name `value`.

## Generate and verify

```sh
npm ci --prefix tools/codegen
npm ci --prefix examples/web
python3 tools/generate_component_properties.py
python3 tools/generate_component_properties.py --check
npm test --prefix tools/codegen
```

Full generation/check requires Node and Xcode swift-format with the repository configuration. Web outputs use pinned Prettier. Native builds use `--check --native-check` without npm: checked-in TS inventory and SHA256 input/native-output hashes must match, and all runtime adapters are recalculated and compared. `generated-type-model.json` is a generated cache, never an authored source. The full gate must also run when changing declarations or templates.

## Declaration boundary

Export interfaces tagged `@shouldExport true` for native output. Use property declarations, imported interface inheritance, primitive string/boolean fields, and the explicit aliases in `shared/types.ts`. Closed string vocabularies must be declared as string-literal union type aliases in `shared/types.ts` (e.g., `export type Orientation = 'vertical' | 'horizontal';`) rather than bare `string`; codegen projects them to native `enum` / `enum class` and C++ `EnumNames<E>` (`core/base/string_enum.h`). Nullable resolved appearance values are `T | null`; native types become optional/nullable. `Float64` maps to Swift CGFloat and Kotlin Double; `Int32` maps to platform Int, with existing integer validation retained in the adapter. Structured aliases map to existing platform appearance types.

This integration intentionally supports the current component field vocabulary. It is not a general TypeScript-to-native compiler. Methods and executable statements are rejected. Mapped/conditional types and utility types such as `Pick` are not supported: ts-gyb may silently lose inherited fields, so declare reusable property interfaces instead. General nested objects, enums, and unions require extending both type mapping/templates and runtime conversion, with regression tests; do not assume ts-gyb's default templates cover this integration. Arbitrary custom component JSON remains a separate registry boundary.

A declaration alone does not add runtime behavior. Add implementation policy and platform registration/consumers, then test creation, update, removal/default restoration, invalid-input rollback, teardown, and consuming platforms. Layout validation/Yoga projection and event semantics remain handwritten. Missing flex fields are not made functional by adding them to an interface. `List.items`/`template`/`cells` are document inputs consumed before native batches; native List receives typed item metadata and orientation, never the original DSL arrays.

2026-10-08: replaces the former single TOML source while preserving its existing property defaults and update policies. This change does not claim new Flex capability or Lynx visual equivalence.
