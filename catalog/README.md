# Component definition source

`component-properties.toml` is the editable source for built-in component
names, child capacity, property applicability, and platform projections. JSON remains the document and mutation input format; the
TOML file is a build-time definition, not a new public document format.

The `groups` tables define reusable props/style fields, their value type,
optional default, and platform update effect. Each `components` table declares
an implementation status and composes those groups. The generator creates the
Core component enum/table, Web component metadata, Core applicable-component support,
component-specific Swift structs, Kotlin data classes, and TypeScript
interfaces/selectors, plus one property update dispatch per platform.
`support = "platform"` generates a registration manifest, child contract, and
typed props for each platform while keeping the component out of Core's fixed
enum. `core = false` marks platform-owned content fields. `coreCustom = true` on a
group keeps its generic Core support for registered custom nodes. Structured border, radius, and shadow values are
decoded once when a property operation is applied. Platform painters consume
the resulting typed values without looking up the original style keys.
Install the pinned Web formatter once, then run:

```sh
npm ci --prefix examples/web
python3 tools/generate_component_properties.py
python3 tools/generate_component_properties.py --check
```

Python 3.11 or newer is required for `tomllib`. Host CMake, Android Gradle,
and iOS Xcode use `--check --native-check` without npm; Web build/test checks
all outputs and Prettier formatting so stale generated files fail the build.

## Current boundary

This source covers the built-in component allowlist and child capacity, plus
content and appearance properties currently consumed by platform components. Layout dimensions and generic
custom component input remain in the JSON operation path. Core value
validation, layout projection, event behavior, and dirty flags remain
handwritten. Ordinary platform components register against generated manifests;
intrinsic leaf measurement remains separate, so these leaves currently need
explicit height or aspect ratio. Component methods are not part of this file; platform
commands and expression functions use their own runtime boundaries.
Registered custom components still receive raw JSON through their registry
API. New List or Scroll behavior requires a shared Catalog decision and
cross-platform runtime fixtures before adding platform implementations.
