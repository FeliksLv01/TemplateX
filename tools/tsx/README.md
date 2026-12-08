# TemplateX TSX compiler

Author a template as a typed default function and import JSX components and helpers from
`templatex`. TypeScript 7.0.2 installs its native checker as `tsc`. Oxc lowers the checked
source to a TemplateX envelope. All imports are compile-time declarations. The host supplies
business data and theme tokens when loading the template.

From the repository root, with Node 22.12 or newer, Python 3, CMake and Ninja:

```sh
npm ci --prefix tools/tsx
npm run generate-types --prefix tools/tsx
cmake --preset host
cmake --build --preset host
node tools/tsx/cli.mjs tools/tsx/examples/card.tsx -o /tmp/card.json --txb /tmp/card.txb
node tools/tsx/test.mjs
```

Omit `--txb` for JSON only. Set `--compiler <path>` to select a native compiler or
`--no-typecheck` to bypass TypeScript checks. AST restrictions still apply. The generated JSON
has an empty `data` object. The card example expects data such as
`{"title":"Field notebook","price":"12.50","level":3}` and a `theme.color.textTitle` token.

## Authoring

- [card.tsx](examples/card.tsx) uses typed component parameters, constant spreads, a conditional
  child and template string interpolation. Local component props must be required fields of
  a same-file interface or object type. Explicit IDs are optional. A Card or Scroll takes one child.
- [typed-list.tsx](examples/typed-list.tsx) shows both List forms. Inline rows have a string
  `id`. Virtual rows have a string `key` and a `type` matching a cell renderer. Each cell renderer
  returns a local component invocation.
- [nested-events.tsx](examples/nested-events.tsx) shows capture, propagation, action chains and
  dispatch-time reads of `event.payload`. Use `set(patch)` for a single state update or supply
  an event configuration with `actions`.

Use initialized constants and a final JSX return. Dynamic values use the Core expression grammar.
Arithmetic and ordering take numbers, logical operators take booleans, and `.length` lowers to
`len`. The available functions are `len`, `concat`, `min`, `max` and `abs`. Static scalar
interpolations fold at build time. Dynamic substitutions must be strings because Core's
`concat` takes strings and its evaluator has no number formatter. Supply formatted prices
as strings. With type checking disabled the host must enforce the substitution types.

The declaration generator reads the catalog type model, Core property definitions and component
applicability tables. After a catalog change run `npm run generate-types --prefix tools/tsx`.
The tests verify declaration freshness, check the examples, compile and load their TXB files
with synthetic data, and exercise TypeScript and AST diagnostics.
