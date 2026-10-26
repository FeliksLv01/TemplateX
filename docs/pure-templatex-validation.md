# Pure TemplateX consolidation (2026-10-26)

The `component` default branch includes controlled CheckBox and single-line TextField components, input/change event validation and dispatch, Scroll/List scrollbar visibility, generated typed contracts, platform implementations, tests, and the meal-order fixture. The public input remains TemplateX JSON with separate template and data.

The independent examples cover template-derived skeletons and local inline-stream playback, plus native comparisons with legacy Hi cards. Legacy comparison requires an explicitly supplied prebuilt simulator host. Its paths are written to ignored `project.local.yml`; generated Xcode projects are ignored. The modern comparison scheme can be generated directly from the checked-in project specification without a legacy host.

## Checks rerun for this consolidation

- Full generated component check and expression generation check: passed.
- `npm test --prefix tools/codegen`: 7 tests passed.
- CMake host build and CTest: 26 tests passed, including CheckBox, TextField and scrollbar coverage.
- `npm test` in `examples/web`: passed, including the existing renderer, expression, incremental update, list, image, event, theme and layout regressions, scrollbar coverage, TextField composition/state synchronization, and CheckBox interaction.
- Web production build and Prettier check: passed. Vite reports the existing advisory for a bundle larger than 500 kB.
- Swift-format strict lint on all pending Swift sources: passed after replacing a `forEach` in the legacy comparison test with a for-in loop.
- Native comparison project generation and synthetic host-configuration checks: passed. Checks cover an explicit products path containing spaces, framework discovery, and preservation of the checked-in template.

The existing host CMake cache referenced a removed Python 3.14 installation. Reconfiguring with the installed Python executable resolved the local build failure; no runtime source change was needed.

Mobile builds, simulator/emulator UI suites, native comparison captures, and inline-stream playback were not rerun for this consolidation. Earlier dated evidence in the focused documents remains historical evidence and is not counted as a new result. No device performance or online service validation is claimed.
