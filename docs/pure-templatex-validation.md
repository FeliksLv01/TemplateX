# Pure TemplateX consolidation (2026-10-26)

The `component` default branch includes controlled CheckBox and single-line TextField components, input/change event validation and dispatch, Scroll/List scrollbar visibility, generated typed contracts, platform implementations, tests. The public input remains TemplateX JSON with separate template and data.

Only portable SDK and synthetic component examples belong in this public repository. Internal host comparison harnesses, business screenshots and business-derived image assets are excluded. Theme tokens are authored synthetic values; image examples use public generated placeholders.

The results below describe validation before the public example cleanup. Later cleanup validation is recorded separately.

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

## Public example cleanup

Internal host comparison and business-specific playback examples, screenshot-derived assets, business screenshots and extracted theme resources were removed. Portable component examples remain. Theme fixtures now contain synthetic colors, and remote-image fixtures use generic generated placeholders. CheckBox keeps its existing normalized geometry and typed library naming.

After cleanup: 26 host tests, all Web regressions (including theme, image, CheckBox and TextField), the Web production build, generation checks, 7 generator tests, and strict Swift lint passed. The iOS example project was regenerated successfully. Native mobile builds and UI suites were not rerun after the fixture substitutions.
