# TXB1 templates

Build the host preset and run `out/cmake/host/bin/templatex_compiler input.json output.txb`. The compiler accepts either the template definition or the existing load envelope. Only the definition goes into the binary. Pass the business data object separately at load time.

```swift
let bytes = try TemplateEngine.compileTemplateToBinary(definition, cacheDirectory: cacheDirectory)
view.loadBinaryTemplate(bytes, data: dataJSON, prefetchKey: key)
```

The cache directory is optional. Each cache file contains an eight-byte little-endian FNV-1a checksum followed by the original TXB1 payload. The checksum covers the source followed by the binary. A hit requires both a matching checksum and a valid TXB1 payload for the current catalog. A miss recompiles the supplied source and atomically replaces the entry. The host owns cache eviction. A direct binary load reports incompatibility to its caller.

## Wire conventions

The 16-byte header and nine-byte directory entries follow the [pipeline design](../../docs/v2-pipeline-architecture.md). The catalog fingerprint is the first eight hexadecimal digits of SHA-256 of the checked-in type model, encoded as a little-endian integer. The models produced by the native source-directory move and native API rename retain their previous wire ID (`0x7b0bfd02`) so existing TXB1 files and caches remain readable. All fixed-width fields are little-endian. Variable-width unsigned integers use base-128 groups, least significant group first. The v1 AST encoder sets header flags to zero.

- The string section contains a count, one more offset than there are strings, and concatenated UTF-8. The decoder copies referenced strings by length into the owned template IR. The caller may release the binary immediately after decoding.
- The node section contains a four-byte count and 34-byte preorder records. Prototype IDs are zero-based ordinals. A parent of `0xffffffff` starts a root. The three ranges count records in the static, binding and event sections. Node flag bits 0 through 3 identify an inline list template, an explicit children array, a cell entry and a cells dictionary.
- Static property records occupy 12 bytes and binding records occupy eight. Built-in property IDs and component IDs come from the native catalog. Property IDs starting at `0x8000` index the custom symbol section. Value tags distinguish booleans, signed 32-bit integers, lossless float or double values, strings, compound constants and packed colors. Color tags preserve the source spelling or use the string pool for mixed-case hex. Constants (section 9) encode nested arrays and objects with bounded counts, interned keys and expression references.
- Explicit catalog defaults have no payload in the static table. Section 10 retains just their node, domain and property ID. Presence matters for required text, component parameters and overrides such as zero padding on Card. The build derives defaults from the catalog runtime policy.
- The expression section stores length-prefixed preorder ASTs with source locations and sorted, conservative JSON Pointer dependencies. The decoder checks operators, arity, object keys, literal types, budgets and dependency summaries before installation. Binding records reference expression ordinals. IR expression references use these ordinals directly for evaluation and static theme paths. No source expression or template JSON text is needed at load time.
- Each 15-byte event record contains name and action string IDs, an optional constant-program offset, a two-byte payload tag and capture/propagation flags. Tags 0 and 1 retain their original meanings (no parameters and legacy parameters). Tag 2 stores an ordered actions array in the constant section, with expressions compiled recursively in step conditions and parameters. The parameter program may be a literal, an expression, or a compound value containing expressions. A missing target action allows a capture-only listener.
- The component section starts with one local-name string ID per prototype, followed by tagged entries for definition roots and parameter declarations, component references and list cells. Definitions and cells refer to prototype ordinals. Extra directory tags are skipped after validating their bounds.

Changing the meaning of existing wire IDs, tags or default markers requires a format-version bump. The host size comparison excludes business data. The benchmark constructs a fresh assembler for each load and measures data ingestion and tree installation together.

## Renderer correspondence

Lynx decodes section routes in `core/template_bundle/template_codec/binary_decoder/template_binary_reader.cc` and constructs elements in `element_binary_reader.cc`. Its `core/renderer/template_assembler.cc` accepts a decoded bundle, and `core/renderer/dom/element_manager.cc` flushes layout and painting operations to the platform consumer. TemplateX decodes the binary and parses JSON into the same owned, typed definition. List edits and event dispatch retain references to its nodes, values and action steps for the lifetime of the installed template. Both inputs use the same Element manager, Yoga layout, painting batches and native consumers. The Web TypeScript renderer continues to consume JSON.
