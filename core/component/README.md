# Typed components and properties

Built-in property applicability covered by `catalog/component-properties.toml`
is generated into `generated_property_support.inc`; the component enum, built-in
table, and ordinary platform-component contract are generated from the same
source. Edit the TOML source, not the generated files. Core value validation,
layout projection, and special event declarations remain handwritten.
Registered custom nodes retain generic support for groups marked
`coreCustom = true`. See [CONTRIBUTING.md](../../CONTRIBUTING.md) for the extension and verification
procedure.

TemplateX is a JSON DSL engine, not a card-specific renderer. The implemented component set is View, Column, Row, Text, Button, List, Image, and Card. The remaining 11 A2UI v0.9.1 Basic Catalog names (AudioPlayer, CheckBox, ChoicePicker, DateTimeInput, Divider, Icon, Modal, Slider, Tabs, TextField, and Video) are registered as placeholders. A placeholder has no property contract or renderer yet, and loading a document that uses one returns `component not implemented: <name>` rather than silently rendering a blank node. Registration does not imply A2UI protocol or Basic Catalog conformance; existing components also need A2UI-specific property and event mapping.

Every implemented visual node accepts the catalog-declared `press` event. `events.press` accepts a `set` action and object `params`, an optional `capture` listener with its own `set` action and `params`, and an optional boolean `stopPropagation` on either listener. The engine dispatches ancestor capture, target capture and target action, then ancestor bubble. Parameters for all listeners read the same state snapshot, and the merged patch commits once; later listeners replace earlier values for the same key. `event` exposes `type`, `payload`, `target`, `currentTarget`, and `phase` (`capture`, `target`, or `bubble`). A target's `stopPropagation` prevents ancestor bubble listeners but does not undo capture listeners that already ran. Platform renderers attach click/tap only to nodes with an event handle and let the core own propagation. Unknown event names fail validation. Image additionally declares `load` and `error`, each with `set` action and object `params`; these are target-only resource events with an object payload containing `url` (and `width`/`height` on success). Input and scroll events remain pending.

`Card` is a visual container with exactly one child, default 16-unit inner padding, and platform-painted background, rounded outline, and (where safe for the current renderer) a subtle shadow. To group multiple elements, wrap them in one `Column` or `Row` child. The TemplateX document format expresses the child as a one-element `children` array; the future A2UI adapter must map the Basic Catalog's `child` ID reference into that tree. `Modal` remains a placeholder because it requires a trigger/content relationship and overlay lifecycle, not merely Card-like styling.

## Modal integration boundary

The A2UI Basic Catalog gives Modal two component-ID references, `trigger` and `content`. Lynx A2UI's `catalog/Modal` renders only the trigger in normal flow, suppresses its normal action dispatch, and uses `lynx-ui` Dialog with local open state, a dimmed backdrop, and outside-tap dismissal. AGenUI likewise keeps content outside the normal layout: its iOS implementation presents an `.overFullScreen` view controller, while Android uses a native `Dialog` with backdrop, close and Back dismissal. TemplateX should retain the protocol relationship and local open state in a dedicated overlay coordinator, not project content into the main Yoga tree. The visual target is a centered, rounded light panel over a dimmed full-screen backdrop; the panel is viewport-constrained (roughly 560 units maximum width and 86% maximum height), with scrolling content when necessary. The overlay receives its own layout/snapshot and a platform renderer, closes on backdrop/explicit close/system Back or Escape/surface teardown, and restores focus to the trigger. This is the target behavior, not implemented support; the current Modal placeholder still fails at load. The iOS integration minimum remains iOS 15.

`View` supports `style.backgroundColor`; `Text` supports `props.text` and `style.color`, `fontSize`, `fontWeight`, `maxLines`, `textAlign` (`left`, `center`, `right`), `lineHeight` (0 for platform default), and `letterSpacing`. Colors currently require `#RRGGBB`, and font weight accepts 100 through 900 in steps of 100. This is a product-focused subset of Lynx's component parameters, not a complete CSS or Lynx property surface.

Text without `style.color` paints black on iOS, Android, and Web. The Web renderer sets this explicitly so the containing demo page's text color cannot change the component default.

`style.width` and `style.height` are shared layout properties for View, Text, Image, and other implemented visual nodes. Each accepts a finite number in `[0,10000]` or the exact keyword `"auto"`. Omitting either dimension has the same auto behavior. A dynamic binding may switch between a number and `"auto"`; Yoga receives its auto dimension and Web removes the fixed CSS size. This keyword does not extend to `minWidth`, `maxWidth`, `minHeight`, `maxHeight`, or other numeric layout properties. Text auto sizing uses native text measurement on mobile and browser layout on Web. Image loading does not provide an intrinsic Yoga measurement; supply a size or `aspectRatio` when the image must occupy space independently of its parent.

`style.aspectRatio` is also shared by every implemented visual node. It is a positive width/height number: with `width: 200` and `aspectRatio: 2`, an unconstrained height resolves to 100. It can be dynamically bound. When both dimensions are fixed, those explicit dimensions determine the frame.

`style.borderRadius` accepts a number, a percentage string, or 1–4 corner values; each corner can have separate horizontal and vertical radii. `borderTopLeftRadius`, `borderTopRightRadius`, `borderBottomRightRadius`, and `borderBottomLeftRadius` override individual corners. Percentages resolve against the painted width and height. The renderer scales overlapping radii to fit the box. `style.borderWidth`, `borderColor`, and `borderStyle` accept one value or 1–4 sides, with corresponding `borderTop/Right/Bottom/LeftWidth/Color/Style` overrides. The `border` and four `borderTop/Right/Bottom/Left` string shorthands accept a width, one of ten CSS border styles, and `#RRGGBB` or `#RRGGBBAA` in any order; Core expands them to longhands before rendering. Explicit longhands take precedence over their shorthand. Yoga reserves each effective border width, including asymmetric widths. These paint/layout properties work on View, Text, Image and other implemented visual nodes; the native Text renderer also offsets glyphs by the border widths. `style.overflow` (`hidden` or `visible`) defaults to `hidden`; rounded clipping uses the resolved outline. The current contract does not include Lynx's logical direction border aliases, general CSS color syntax, or slash-form radius strings.

Card retains its default 12-unit radius and outset shadow: color `#173b36` at `0x14/255` opacity, x offset 0, y offset 3, spread 0, and blur 16. Every implemented visual node also accepts `style.boxShadow` as an array of layers. Each layer is `[offsetX, offsetY, blur, spread, inset, color]`, where lengths are logical units, `inset` is `0` or `1`, and `color` is `#RRGGBB` or `#RRGGBBAA`. An explicit array replaces the Card default, including an empty array. Shadow changes are paint-only. Ancestor overflow clipping applies to descendant shadows.

`Image` requires either `props.url` or the Lynx-style alias `props.src`. It accepts `props.description` (accessibility text), `props.placeholder` (an optional image URL), and either `props.fit` (`fill`, `contain`, `cover`, `none`, `scaleDown`) or `props.mode` (`scaleToFill`, `aspectFit`, `aspectFill`, `center`). The alias pairs cannot be supplied together. Mode values are normalized to fit values before rendering. Neither an image URL nor a downloaded bitmap is used as an intrinsic layout measurement: templates should supply dimensions or an aspect ratio. C++ validates and forwards resolved properties; the platform loader fetches and decodes images. The iOS demo uses SDWebImage and the Android demo uses Glide for HTTPS images; stale requests are cancelled. Web uses the browser's image loader. Only the main image emits `load` or `error`; placeholder completion does not. Image loading does not change Yoga frames implicitly. A host may replace the demo loader without changing the core.

`property_catalog.h` assigns every supported property a stable `PropertyId`, a `props` or `style` domain, a value type, an applicable component set, and an update scope. The document runtime evaluates a dynamic value first, validates it against this definition, then maps the typed property to content, interaction state, text measurement, or `LayoutStyle`. `ApplyLayoutProperty` is the single projection point for Yoga-facing values. A property cannot silently fall through to `flexGrow`, and an unsupported property fails instead of being ignored.

`Value` keeps null, booleans, and numbers inline; strings, objects, and arrays share immutable storage on copy. `ShallowCopy` duplicates one container level and retains nested containers, while `Clone` recursively duplicates them. State patches copy the top-level map and share unchanged subtrees. In the layout wrapper, paint-only Catalog properties update the node snapshot and painting mutations without invalidating Yoga; measure, layout, structure, and the internal `flexDirection` update do invalidate layout.

The design follows the division visible in Lynx's `core/renderer/css/layout_property.h`, `core/renderer/dom/element.cc` (`SetStyleInternal`), and `core/renderer/dom/fiber/fiber_element.cc` (`UpdateLayoutNodeStyle`): a property identifier and classification determine whether the layout subsystem consumes a resolved value. It does **not** copy Lynx's complete CSS parser, computed style, or style inheritance. Our input remains structured JSON and our initial property subset is deliberately narrower.

## Host-defined native components

An engine instance may register a business component before loading a document, for example `{"name":"BusinessBadge","props":{"label":"string","count":"number"}}`. The template then uses `{"id":"badge","type":"BusinessBadge","props":{"label":"${data.label}","count":"${data.count}"},"style":{"height":24}}`. Registration is instance-local; built-in names and duplicate names are rejected. Unknown props or values of the wrong declared type fail the load or data update transaction. Resolved props are forwarded in each node snapshot under `props`, and the node retains its business type name. The host must register a matching native/React factory; TemplateX does not create business views in C++.

Dynamic custom leaf components still require explicit `style.height` or `style.aspectRatio`; their typed props are paint-only. TOML-declared platform components use generated prop manifests and typed platform inputs. `CatalogBadge` exercises a leaf and `CatalogContainer` exercises child attachment and automatic container size without a per-component Core enum branch. Platform registration remains required before loading JSON. Intrinsic leaf measurement, versioned Catalog negotiation and fallback components remain outside this migration. NativeRenderer owns create/update/remove and resource teardown. The integration follows Lynx's host-registration boundary (`LynxConfig.registerUI:withName:` on Apple) without importing Lynx Runtime. Modal presenter replacement is a separate overlay-coordinator extension; the current Modal is still a placeholder.

## Reusable compositions

A composition is authored from existing TemplateX components and needs no platform factory. In the current document format, `template.components` maps a definition name to typed input props and one root node. A use site has `type: "Component"`, a `component` definition name, and `props` evaluated in its parent's scope. For example:

```json
{
  "template": {
    "components": {
      "HeadingBlock": {
        "props": {"label": "string"},
        "root": {"id": "root", "type": "Text", "props": {"text": "${props.label}"}, "style": {"height": 20}}
      }
    },
    "root": {"id": "heading", "type": "Component", "component": "HeadingBlock",
             "props": {"label": "${data.title}"}}
  },
  "data": {"title": "Hello"}
}
```

The use-site expression reads root `data`; the definition sees only its own `props` (and `item/index` inside lists, or `event` during dispatch). Nested compositions forward inputs explicitly. Each use expands to separately identified primitive nodes (for example `heading/root`), so two uses do not share view identity or event handles. The implementation rejects unknown/missing inputs, type mismatches, recursive references, and expanded-node budget overflow. A use site may override supported root `style` properties. As an intentionally simple first slice, any changed root-data field rebuilds a document containing compositions; there is no component-level dependency index, slots, source map, external definition package, or version negotiation yet. The `${...}` spelling is a demo syntax, not a frozen public DSL contract.

Expression dependency reads are stored with the typed property definition. Data updates reevaluate affected bindings; the update scope determines whether the layout cache must be invalidated. List `items` is structural and currently rebuilds the document's node structure. Adding new properties should extend the catalog, validation, and typed projection together, followed by shared JSON and platform tests.
