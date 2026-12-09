#!/usr/bin/env python3
"""Generate the three platform property projections from one versioned catalog."""

import argparse
import json
import re
import subprocess
import hashlib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PRETTIER = ROOT / "examples/web/node_modules/.bin/prettier"
SOURCE = ROOT / "catalog/generated-type-model.json"
sys.path.insert(0, str(ROOT / "tools/codegen"))
from runtime_policy import COMPONENTS, GROUPS, FIELDS, SCOPED_FIELDS
OUTPUTS = {
    "core": ROOT / "core/component/generated_property_support.inc",
    "core_components": ROOT / "core/component/generated_components.inc",
    "core_enums": ROOT / "core/component/generated_enums.inc",
    "core_platform_components": ROOT / "core/component/generated_platform_components.inc",
    "core_types": ROOT / "core/component/generated_component_types.inc",
    "swift": ROOT / "platform/ios/generated/GeneratedNodeProperties.swift",
    "kotlin": ROOT / "platform/android/library/src/main/java/com/templatex/android/generated/GeneratedNodeProperties.kt",
    "typescript": ROOT / "platform/web/generated_node_properties.ts",
    "typescript_components": ROOT / "platform/web/generated_components.ts",
}
SPECIAL_TYPES = {
    "richSpans": ("[RichSpan]?", "List<RichSpan>?", "RichSpans|null", "parseRichSpans"),
    "cornerRadius": ("CornerRadius?", "CornerRadius?", "CornerRadius|null", "parseCornerRadius"),
    "cornerRadii": ("[CornerRadius]?", "List<CornerRadius>?", "CornerRadius[]|null", "parseCornerRadii"),
    "edgeNumbers": ("[CGFloat]?", "List<Double>?", "number[]|null", "parseEdgeNumbers"),
    "edgeStrings": ("[String]?", "List<String>?", "string[]|null", "parseEdgeStrings"),
    "optionalNumber": ("CGFloat?", "Double?", "number|null", "parseOptionalNumber"),
    "optionalString": ("String?", "String?", "string|null", "parseOptionalString"),
    "shadowLayers": ("[ShadowLayer]?", "List<ShadowLayer>?", "ShadowLayer[]|null", "parseShadowLayers"),
}
KINDS = {"string", "boolean", "number", "integer", "array", *SPECIAL_TYPES}
UPDATES = {"none", "component", "appearance", "interaction", "componentAndAppearance"}
# Closed string vocabularies from catalog/shared/types.ts, keyed by enum name.
ENUMS = {}


def enum_name(kind):
    return kind[len("enum:"):] if kind.startswith("enum:") else None


def enum_case(value, language):
    if language == "kotlin":
        return re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", value).upper()
    if language == "core":
        return "k" + value[0].upper() + value[1:]
    return value


def wire_type(kind):
    return "string" if enum_name(kind) else kind


WIRE_NAMES = {slot: name for (_, name), slot in SCOPED_FIELDS.items()}

def scoped_slots(properties):
    for prop in properties:
        slot = prop["name"]
        if slot in WIRE_NAMES:
            for component in prop["components"]:
                yield component, prop["domain"], WIRE_NAMES[slot], slot


def catalog():
    model = json.loads(SOURCE.read_text())
    ENUMS.clear()
    ENUMS.update(model.get("enums", {}))
    KINDS.update(f"enum:{name}" for name in ENUMS)
    actual_contracts = {str(file.relative_to(ROOT)) for directory in ("shared", "components")
                        for file in (ROOT / "catalog" / directory).glob("*.ts")}
    cached_contracts = {path for path in model["inputs"] if path.endswith(".ts")}
    if actual_contracts != cached_contracts:
        raise ValueError("stale contract file inventory; regenerate component types")
    for path, digest in {**model["inputs"], **model["nativeOutputs"]}.items():
        file = ROOT / path
        if not file.exists() or hashlib.sha256(file.read_bytes()).hexdigest() != digest:
            raise ValueError(f"stale type contract: {path}; run npm ci --prefix tools/codegen and regenerate")
    missing = {name for name, entry in COMPONENTS.items() if entry.get("support") != "placeholder"} - set(model["components"])
    if missing:
        raise ValueError(f"missing component type declaration: {sorted(missing)}")
    unknown = set(model["components"]) - set(COMPONENTS)
    if unknown:
        raise ValueError(f"missing component runtime policy: {sorted(unknown)}")
    data = {"version": 1, "components": {}, "groups": {}}
    for name, policy in COMPONENTS.items():
        groups = model["components"].get(name, {}).get("groups", [])
        entry = dict(policy)
        if "inputGroup" in entry:
            input_group = entry.pop("inputGroup")
            groups = [input_group if group == "listRender" else group for group in groups]
        data["components"][name] = {**entry, "groups": groups}
    for name, group in model["groups"].items():
        data["groups"][name] = dict(GROUPS.get(name, {}))
        for domain, fields in group.items():
            slots = {SCOPED_FIELDS.get((name, field), field): definition for field, definition in fields.items()}
            data["groups"][name][domain] = {
                slot: {**slots[slot], **FIELDS[f"{domain}:{slot}"]}
                for slot in sorted(slots, key=lambda slot: list(FIELDS).index(f"{domain}:{slot}"))
            }
    if (data.get("version") != 1 or set(data) != {"version", "components", "groups"}
        or not isinstance(data.get("components"), dict) or not isinstance(data.get("groups"), dict)):
        raise ValueError("unsupported component property catalog")
    properties_by_key = {}
    for component, entry in data["components"].items():
        if (not re.fullmatch(r"[A-Z][A-Za-z0-9]*", component)
            or set(entry) - {"groups", "children", "support", "nodeFields"}
            or "groups" not in entry or not isinstance(entry["groups"], list)
            or len(set(entry["groups"])) != len(entry["groups"])
            or not isinstance(entry.get("children", False), bool)
            or not isinstance(entry.get("nodeFields", []), list)
            or any(not isinstance(field, str) or field not in {"template", "cells"}
                   for field in entry.get("nodeFields", []))
            or len(set(field for field in entry.get("nodeFields", []) if isinstance(field, str))) != len(entry.get("nodeFields", []))
            or entry.get("support", "implemented") not in {"implemented", "placeholder", "platform"}
            or (entry.get("support") == "placeholder" and entry["groups"])):
            raise ValueError(f"invalid component: {component}")
        for group in entry["groups"]:
            if group not in data["groups"]:
                raise ValueError(f"unknown property group: {group}")
            core_custom = data["groups"][group].get("coreCustom", False)
            if not isinstance(core_custom, bool):
                raise ValueError(f"invalid coreCustom in property group: {group}")
            for domain, definitions in data["groups"][group].items():
                if domain == "coreCustom":
                    continue
                if domain not in {"props", "style"} or not isinstance(definitions, dict):
                    raise ValueError(f"invalid property domain in group: {group}")
                for name, definition in definitions.items():
                    key = (domain, name)
                    if key not in properties_by_key:
                        properties_by_key[key] = {"domain": domain, "name": name, **definition,
                                                  "coreCustom": core_custom, "components": []}
                    prop = properties_by_key[key]
                    if (any(prop.get(field) != definition.get(field) for field in ("type", "default", "update", "core", "projection"))
                        or prop["coreCustom"] != core_custom):
                        raise ValueError(f"conflicting property definition: {key}")
                    if component not in prop["components"]:
                        prop["components"].append(component)
    properties = list(properties_by_key.values())
    seen = set()
    for prop in properties:
        key = (prop["domain"], prop["name"])
        if key in seen or prop["domain"] not in {"props", "style"}:
            raise ValueError(f"duplicate/invalid property: {key}")
        seen.add(key)
        expected = {"domain", "name", "type", "components", "update", "coreCustom"}
        if "core" in prop:
            expected.add("core")
        if "projection" in prop:
            expected.add("projection")
        if (set(prop) != (expected if prop["type"] in SPECIAL_TYPES or prop.get("projection") == "input" else expected | {"default"})
            or not re.fullmatch(r"[a-z][A-Za-z0-9]*", prop["name"])
            or prop["type"] not in KINDS or prop["update"] not in UPDATES
            or prop.get("projection", "platform") not in {"platform", "input"}
            or (prop["type"] == "array") != (prop.get("projection") == "input")
            or (prop.get("projection") == "input" and
                (prop["domain"] != "props" or prop["update"] != "none"))
            or ("core" in prop and not isinstance(prop["core"], bool))
            or not isinstance(prop["coreCustom"], bool)
            or not isinstance(prop["components"], list) or not prop["components"]
            or len(set(prop["components"])) != len(prop["components"])):
            raise ValueError(f"invalid type, update or components: {key}")
        kind = prop["type"]
        if kind in SPECIAL_TYPES or prop.get("projection") == "input":
            continue
        default = prop["default"]
        if enum_name(kind) and default not in ENUMS[enum_name(kind)]:
            raise ValueError(f"invalid enum default: {key}")
        if ((kind == "string" and not isinstance(default, str)) or
            (kind == "boolean" and not isinstance(default, bool)) or
            (kind in {"number", "integer"} and (isinstance(default, bool) or not isinstance(default, (int, float)))) or
            (kind == "integer" and not isinstance(default, int))):
            raise ValueError(f"invalid default: {key}")
    for component, entry in data["components"].items():
        if entry.get("support") != "platform":
            continue
        for prop in (p for p in properties if component in p["components"]):
            if prop["domain"] == "props" and prop["type"] not in {"string", "number", "boolean", "integer"}:
                raise ValueError(f"unsupported platform component prop type: {component}.{prop['name']}")
            if prop.get("core", True) and not prop["coreCustom"]:
                raise ValueError(f"platform style needs generic Core support: {component}.{prop['name']}")
    return data["components"], properties


def core_components(components):
    lines = ["// Generated by tools/generate_component_properties.py. Do not edit.",
             "constexpr std::array components = {"]
    for name, entry in components.items():
        if entry.get("support") == "platform":
            continue
        children = str(entry.get("children", False)).lower()
        support = "kPlaceholder" if entry.get("support") == "placeholder" else "kImplemented"
        line = f'    ComponentDefinition{{ComponentType::k{name}, "{name}", {children}, ComponentSupport::{support}}},'
        if len(line) > 100:
            first, last = line.split(" ComponentSupport::")
            lines += [first + "", "                        ComponentSupport::" + last]
        else:
            lines.append(line)
    lines += ["};", "", "bool GeneratedSupportsNodeField(std::string_view component, std::string_view field) {"]
    for name, entry in components.items():
        for field in entry.get("nodeFields", []):
            lines += [f'  if (component == "{name}" && field == "{field}") {{', "    return true;", "  }"]
    lines += ["  return false;", "}", ""]
    return "\n".join(lines)


def core_enums():
    lines = ["// Generated by tools/generate_component_properties.py. Do not edit."]
    for name, values in ENUMS.items():
        cases = ", ".join(enum_case(value, "core") for value in values)
        names = ", ".join(f'"{value}"' for value in values)
        lines += [f"enum class {name} : uint8_t {{ {cases} }};", "template <>", f"struct EnumNames<{name}> {{",
                  f"  static constexpr std::array<std::string_view, {len(values)}> kNames = {{{names}}};", "};", ""]
    return "\n".join(lines)


def core_types(components):
    lines = ["// Generated by tools/generate_component_properties.py. Do not edit."]
    line = ""
    names = [name for name, entry in components.items() if entry.get("support") != "platform"]
    names.insert(names.index("Video") + 1, "Custom")  # Preserve the TXB1 custom component ID.
    for name in names:
        part = f"k{name},"
        if line and len(line + " " + part) > 100:
            lines.append(line)
            line = "    " + part
        else:
            line += (" " if line else "") + part
    lines.append(line)
    lines.append("")
    return "\n".join(lines)


def core_platform_components(components, properties):
    lines = ["// Generated by tools/generate_component_properties.py. Do not edit.",
             "bool GeneratedIsPlatformComponent(std::string_view component) {"]
    names = [name for name, entry in components.items() if entry.get("support") == "platform"]
    lines.append("  return " + (" || ".join(f'component == "{name}"' for name in names) if names else "false") + ";")
    lines += ["}", "std::optional<std::string_view> GeneratedPlatformPropType(std::string_view component,",
              "                                                          std::string_view name) {"]
    for name in names:
        lines.append(f'  if (component == "{name}") {{')
        for prop in properties:
            if name in prop["components"] and prop["domain"] == "props":
                kind = "number" if prop["type"] == "integer" else prop["type"]
                lines.append(f'    if (name == "{prop["name"]}") return "{kind}";')
        lines.append("  }")
    lines += ["  return std::nullopt;", "}", "size_t GeneratedPlatformPropCount(std::string_view component) {"]
    for name in names:
        count = sum(name in prop["components"] and prop["domain"] == "props" for prop in properties)
        lines.append(f'  if (component == "{name}") return {count};')
    lines += ["  return 0;", "}", "bool GeneratedPlatformChildren(std::string_view component) {"]
    for name in names:
        value = str(components[name].get("children", False)).lower()
        lines.append(f'  if (component == "{name}") return {value};')
    lines += ["  return false;", "}", ""]
    return "\n".join(lines)


def typescript_components(components, properties):
    lines = ["// Generated by tools/generate_component_properties.py. Do not edit.",
             "export const generatedComponents = {"]
    for name, entry in components.items():
        children = str(entry.get("children", False)).lower()
        support = entry.get("support", "implemented")
        fields = json.dumps(entry.get("nodeFields", []))
        lines.append(f'  {name}: {{children: {children}, support: "{support}", nodeFields: {fields}}},')
    lines += ["} as const;", "", "export const generatedPlatformManifests = {"]
    for name, entry in components.items():
        if entry.get("support") != "platform":
            continue
        lines.append(f'  {name}: {platform_manifest(name, properties, components)},')
    lines += ["} as const;", "",
              "export function generatedComponent(type: string): {children: boolean; support: string; nodeFields: readonly string[]}|undefined {",
              "  return generatedComponents[type as keyof typeof generatedComponents];",
              "}", "export function generatedPlatformManifest(type: string): {name: string; props: Record<string, string>; children: boolean}|undefined {",
              "  return generatedPlatformManifests[type as keyof typeof generatedPlatformManifests];",
              "}", ""]
    return "\n".join(lines)


def literal(value, language):
    if isinstance(value, bool):
        return str(value).lower()
    if isinstance(value, str):
        return json.dumps(value, ensure_ascii=False)
    if language == "kotlin" and isinstance(value, (int, float)):
        return str(float(value))
    return str(value)


def default_literal(prop, language):
    if prop["type"] in SPECIAL_TYPES:
        return "nil" if language == "swift" else "null"
    name = enum_name(prop["type"])
    if name and language == "swift":
        return "." + enum_case(prop["default"], language)
    if name and language == "kotlin":
        return f'{name}.{enum_case(prop["default"], language)}'
    if language == "kotlin" and prop["type"] == "integer":
        return str(prop["default"])
    return literal(prop["default"], language)


def component_fields(properties):
    rendered = [prop for prop in properties if prop.get("projection") != "input"]
    orders = json.loads(SOURCE.read_text())["componentFieldOrder"]
    result = {}
    for component in dict.fromkeys(component for prop in rendered for component in prop["components"]):
        order = {name: index for index, name in enumerate(orders[component])}
        result[component] = sorted((prop for prop in rendered if component in prop["components"]),
                                   key=lambda prop: order[WIRE_NAMES.get(prop["name"], prop["name"])])
    return result


def platform_manifest(name, properties, catalog_components):
    props = {prop["name"]: "number" if prop["type"] == "integer" else prop["type"]
             for prop in properties if name in prop["components"] and prop["domain"] == "props"}
    return json.dumps({"name": name, "props": props, "children": bool(catalog_components[name].get("children", False))}, separators=(",", ":"))


def platform_fields(name, properties):
    return [prop for prop in properties if name in prop["components"] and prop["domain"] == "props"
            and prop.get("projection") != "input"]


def core(properties, components):
    header = (ROOT / "core/component/property_catalog.h").read_text()
    ids = set(re.findall(r"\bk([A-Z][A-Za-z0-9]*)\b", header.split("enum class PropertyId", 1)[1].split("};", 1)[0]))
    lines = ["// Generated by tools/generate_component_properties.py. Do not edit.",
             "std::optional<bool> GeneratedSupports(ComponentType component, PropertyId property) {",
             "  switch (property) {"]
    for prop in properties:
        if prop.get("core", True) is False:
            continue
        property_id = prop["name"][0].upper() + prop["name"][1:]
        if property_id not in ids:
            raise ValueError(f"Core property ID missing: {prop['name']}")
        conditions = [f"component == ComponentType::k{value}" for value in prop["components"]
                      if components[value].get("support") != "platform"]
        if prop["coreCustom"]:
            conditions.append("component == ComponentType::kCustom")
        lines.append(f"    case PropertyId::k{property_id}:")
        line = "      return "
        for condition in conditions:
            separator = "" if line.endswith("return ") else " || "
            if len(line + separator + condition + ";") > 100 and separator:
                lines.append(line + " ||")
                line = "             " + condition
            else:
                line += separator + condition
        lines.append(line + ";")
    lines += ["    default:", "      return std::nullopt;", "  }", "}", ""]
    return "\n".join(lines)


def is_border_style(name):
    return name.startswith("border") and name.endswith("Style")


def swift(properties, catalog_components):
    lines = ["import CoreGraphics", "", "enum GeneratedUpdate {", "    case none, component, appearance, interaction, componentAndAppearance", "}", ""]
    lines.append("enum ComponentType: String {")
    for name in catalog_components:
        case = name[0].lower() + name[1:]
        if case == "switch":
            case = "`switch`"
        lines.append(f'    case {case} = "{name}"')
    lines += ["}", ""]
    types = {"string": "String", "boolean": "Bool", "number": "CGFloat", "integer": "Int"}
    types.update({kind: values[0] for kind, values in SPECIAL_TYPES.items()})
    types.update({f"enum:{name}": name for name in ENUMS})
    lines += ["private func txPropertySlot(_ component: String, _ domain: RenderOperation.Domain, _ name: String) -> String {",
              "    switch (component, domain, name) {"]
    for component, domain, wire, slot in scoped_slots(properties):
        lines.append(f'    case ("{component}", .{domain}, "{wire}"): return "{slot}"')
    lines += ["    default: return name", "    }", "}", ""]
    lines.append("struct GeneratedNodeProperties {")
    for prop in properties:
        lines.append(f'    private(set) var {prop["name"]}: {types[prop["type"]]} = {default_literal(prop, "swift")}')
        name = prop["name"]
        if is_border_style(name):
            decoded = "decoded" + name[0].upper() + name[1:]
            is_list = name == "borderStyle"
            expr = f'{name}?.map' if is_list else f'{name}.map'
            lines[-1] += ' {'
            lines += [f'        didSet {{ {decoded} = {expr} {{ BorderStyle(rawValue: $0) ?? .unknown }} }}', '    }']
            lines.append(f'    private(set) var {decoded}: {"[BorderStyle]" if is_list else "BorderStyle"}?')

    for component, fields in component_fields(properties).items():
        lines += ["", f"    var {component[0].lower() + component[1:]}Properties: Generated{component}Properties {{", f"        Generated{component}Properties("]
        for index, prop in enumerate(fields):
            suffix = "," if index < len(fields) - 1 else ""
            lines.append(f'            {WIRE_NAMES.get(prop["name"], prop["name"])}: {prop["name"]}{suffix}')
        lines += ["        )", "    }"]
    lines += ["", "    mutating func apply(_ component: String, domain: RenderOperation.Domain, name: String, value: PropertyInput)", "        -> GeneratedUpdate?", "    {", "        let slot = txPropertySlot(component, domain, name)", "        switch (domain, slot) {"]
    for prop in properties:
        name, kind = prop["name"], prop["type"]
        lines.append(f'        case (.{prop["domain"]}, "{name}"):')
        components = ", ".join(literal(value, "swift") for value in prop["components"])
        if len(f'            guard [{components}].contains(component) else {{') > 120:
            lines += ['            guard', '                [']
            line = '                    '
            for value in prop["components"]:
                part = literal(value, "swift") + ','
                if len(line) + len(part) + 1 > 110:
                    lines.append(line)
                    line = '                    ' + part
                else:
                    line += (" " if line.strip() else "") + part
            lines += [line, '                ].contains(component)', '            else {',
                      '                return nil', '            }']
        elif len(components) > 65:
            lines += [f'            guard [{components}].contains(component) else {{', '                return nil', '            }']
        else:
            lines.append(f'            guard [{components}].contains(component) else {{ return nil }}')
        if kind == "optionalNumber":
            lines.append(f'            {name} = value.number.map {{ CGFloat($0) }}')
        elif kind == "optionalString":
            lines.append(f'            {name} = value.text')
        elif kind in SPECIAL_TYPES:
            lines.append(f'            {name} = tx{SPECIAL_TYPES[kind][3][0].upper() + SPECIAL_TYPES[kind][3][1:]}(value)')
        elif enum_name(kind):
            converted = f"value.text.flatMap({enum_name(kind)}.init(rawValue:))"
            lines.append(f'            {name} = {converted} ?? {default_literal(prop, "swift")}')
        else:
            accessor = {"string": "text", "boolean": "boolean", "number": "number", "integer": "number"}[kind]
            converted = f"value.{accessor}"
            if kind == "integer":
                converted += ".map { Int($0) }"
            elif kind == "number":
                converted += ".map { CGFloat($0) }"
            target = "self.value" if name == "value" else name
            lines.append(f'            {target} = {converted} ?? {default_literal(prop, "swift")}')
        lines.append(f'            return GeneratedUpdate.{prop["update"]}')
    lines += ["        default: return nil", "        }", "    }", "}", ""]
    lines += ["enum GeneratedCatalogManifest {", "    static func value(for name: String) -> String? {", "        switch name {"]
    for name, entry in catalog_components.items():
        if entry.get("support") == "platform":
            lines.append(f'        case "{name}": return {json.dumps(platform_manifest(name, properties, catalog_components))}')
    lines += ["        default: return nil", "        }", "    }", "}", ""]
    names = [name for name, entry in catalog_components.items() if entry.get("support") == "platform"]
    for name in names:
        lines.append(f"extension {name}Props {{")
        lines += ["", "    init(_ source: GeneratedNodeProperties) {"]
        for prop in platform_fields(name, properties):
            lines.append(f'        {prop["name"]} = source.{prop["name"]}')
        lines += ["    }", "}", ""]
    lines.append("public enum CatalogProps {")
    for name in names:
        lines.append(f"    case {name[0].lower() + name[1:]}({name}Props)")
    lines += ["}", "", "func txCatalogProps(_ name: String, _ source: GeneratedNodeProperties) -> CatalogProps? {",
              "    switch name {"]
    for name in names:
        lines.append(f'    case "{name}": return .{name[0].lower() + name[1:]}({name}Props(source))')
    lines += ["    default: return nil", "    }", "}", ""]
    return "\n".join(lines)


def kotlin(properties, catalog_components):
    lines = ["package com.templatex.android", "", "enum class GeneratedUpdate { NONE, COMPONENT, APPEARANCE, INTERACTION, COMPONENT_AND_APPEARANCE }", ""]
    lines.append("internal enum class ComponentType(val wireName: String) {")
    cases = [f'    {enum_case(name, "kotlin")}("{name}")' for name in catalog_components]
    lines += [",\n".join(cases) + ";", "", "    companion object {",
              "        private val byName = entries.associateBy { it.wireName }",
              "        fun fromWireName(name: String?): ComponentType? = byName[name]", "    }", "}", ""]
    types = {"string": "String", "boolean": "Boolean", "number": "Double", "integer": "Int"}
    types.update({kind: values[1] for kind, values in SPECIAL_TYPES.items()})
    types.update({f"enum:{name}": name for name in ENUMS})
    lines += ['private fun propertySlot(component: String, domain: String, name: String) = when ("$component:$domain:$name") {']
    for component, domain, wire, slot in scoped_slots(properties):
        lines.append(f'    "{component}:{domain}:{wire}" -> "{domain}:{slot}"')
    lines += ['    else -> "$domain:$name"', "}", ""]
    lines.append("class GeneratedNodeProperties {")
    for prop in properties:
        lines += [f'    var {prop["name"]}: {types[prop["type"]]} = {default_literal(prop, "kotlin")}', "        private set"]
        name = prop["name"]
        if is_border_style(name):
            decoded = "decoded" + name[0].upper() + name[1:]
            is_list = name == "borderStyle"
            conversion = "map" if is_list else "let"
            lines[-1] = "        private set(value) {"
            lines += ["            field = value", f"            {decoded} = value?.{conversion}(BorderStyle::decode)", "        }",
                      f'    internal var {decoded}: {"List<BorderStyle>" if is_list else "BorderStyle"}? = null', "        private set"]

    for component, fields in component_fields(properties).items():
        name = component[0].lower() + component[1:]
        lines += ["", f"    val {name}Properties: Generated{component}Properties", f"        get() = Generated{component}Properties("]
        for index, prop in enumerate(fields):
            suffix = "," if index < len(fields) - 1 else ""
            lines.append(f'            {WIRE_NAMES.get(prop["name"], prop["name"])} = {prop["name"]}{suffix}')
        lines.append("        )")
    lines += ["", "    fun apply(component: String, domain: String, name: String, value: Any?): GeneratedUpdate? = when (propertySlot(component, domain, name)) {"]
    for prop in properties:
        name, kind = prop["name"], prop["type"]
        conversion = {
            "string": f'(value as? String) ?: {default_literal(prop, "kotlin")}',
            "boolean": f'(value as? Boolean) ?: {default_literal(prop, "kotlin")}',
            "number": f'(value as? Number)?.toDouble() ?: {default_literal(prop, "kotlin")}',
            "integer": f'(value as? Number)?.toInt() ?: {default_literal(prop, "kotlin")}',
        }.get(kind, f'{SPECIAL_TYPES[kind][3]}(value)' if kind in SPECIAL_TYPES else '')
        if enum_name(kind):
            conversion = f'{enum_name(kind)}.fromWireName(value as? String) ?: {default_literal(prop, "kotlin")}'
        components = ", ".join(literal(value, "kotlin") for value in prop["components"])
        update = "COMPONENT_AND_APPEARANCE" if prop["update"] == "componentAndAppearance" else prop["update"].upper()
        target = 'this.value' if name == 'value' else name
        lines.append(f'        "{prop["domain"]}:{name}" -> if (component in setOf({components})) {{ {target} = {conversion}; GeneratedUpdate.{update} }} else null')
    lines += ["        else -> null", "    }", "}", ""]
    lines += ["internal object GeneratedCatalogManifest {", "    fun value(name: String): String? = when (name) {"]
    for name, entry in catalog_components.items():
        if entry.get("support") == "platform":
            lines.append(f'        "{name}" -> {json.dumps(platform_manifest(name, properties, catalog_components))}')
    lines += ["        else -> null", "    }", "}", ""]
    names = [name for name, entry in catalog_components.items() if entry.get("support") == "platform"]
    lines += ["sealed interface CatalogProps", ""]
    lines += ["internal fun txCatalogProps(name: String, source: GeneratedNodeProperties): CatalogProps? = when (name) {"]
    for name in names:
        args = ", ".join(f'{prop["name"]} = source.{prop["name"]}' for prop in platform_fields(name, properties))
        lines.append(f'    "{name}" -> {name}Props({args})')
    lines += ["    else -> null", "}", ""]
    return "\n".join(lines)


def typescript(properties):
    lines = ["import {parseRichSpans,type RichSpans} from './rich_spans';", "import {parseCornerRadius,parseCornerRadii,parseEdgeNumbers,parseEdgeStrings,parseOptionalNumber,parseOptionalString,parseShadowLayers,type CornerRadius,type ShadowLayer} from './appearance_values';", "", "export type GeneratedUpdate = 'none'|'component'|'appearance'|'interaction'|'componentAndAppearance';"]
    types = {"string": "string", "boolean": "boolean", "number": "number", "integer": "number"}
    types.update({kind: values[2] for kind, values in SPECIAL_TYPES.items()})
    types.update({f"enum:{name}": name for name in ENUMS})
    if ENUMS:
        lines.insert(2, f"import type {{ {', '.join(ENUMS)} }} from '../../catalog/shared/types';")
    lines += ["function propertySlot(component:string, domain:string, name:string) {", "switch (component+':'+domain+':'+name) {"]
    for component, domain, wire, slot in scoped_slots(properties):
        lines.append(f'case "{component}:{domain}:{wire}": return "{domain}:{slot}";')
    for component, domain, _, slot in scoped_slots(properties):
        lines.append(f'case "{component}:{domain}:{slot}": return "";')
    lines += ["default: return domain+':'+name;", "}", "}"]
    names = list(component_fields(properties))
    for component in names:
        file = component[0].lower() + component[1:]
        lines.append(f"import type {{ Generated{component}Properties }} from '../../catalog/components/{file}';")
        lines.append(f"export type {{ Generated{component}Properties }} from '../../catalog/components/{file}';")
    lines.append("export interface GeneratedNodeProperties {")
    for prop in properties:
        if prop.get("projection") == "input":
            continue
        lines.append(f'  {prop["name"]}: {types[prop["type"]]};')
    lines.append("}")
    for component, fields in component_fields(properties).items():
        lines.append(f"export function select{component}Properties(current: GeneratedNodeProperties): Generated{component}Properties {{")
        lines.append("  return {")
        for prop in fields:
            lines.append(f'    {WIRE_NAMES.get(prop["name"], prop["name"])}: current.{prop["name"]},')
        lines += ["  };", "}"]
    lines += ["export function createGeneratedNodeProperties(): GeneratedNodeProperties {", "  return {"]
    for prop in properties:
        if prop.get("projection") == "input":
            continue
        lines.append(f'    {prop["name"]}: {default_literal(prop, "typescript")},')
    lines += ["  };", "}", "export function supportsGeneratedNodeProperty(component: string, domain: 'props'|'style', name: string): boolean {", "  switch (propertySlot(component, domain, name)) {"]
    for prop in properties:
        components = ", ".join(literal(value, "typescript") for value in prop["components"])
        lines.append(f'    case "{prop["domain"]}:{prop["name"]}": return [{components}].includes(component);')
    lines += ["    default: return false;", "  }", "}", "export function generatedNodePropertyType(component: string, domain: 'props'|'style', name: string): string|null {", "  if (!supportsGeneratedNodeProperty(component, domain, name)) return null;", "  switch (propertySlot(component, domain, name)) {"]
    for prop in properties:
        lines.append(f'    case "{prop["domain"]}:{prop["name"]}": return "{wire_type(prop["type"])}";')
    lines += ["    default: return null;", "  }", "}", "export function applyGeneratedNodeProperty(", "  current: GeneratedNodeProperties, component: string, domain: 'props'|'style', name: string, value: unknown", "): {properties: GeneratedNodeProperties; update: GeneratedUpdate}|null {", "  switch (propertySlot(component, domain, name)) {"]
    for prop in properties:
        if prop.get("projection") == "input":
            continue
        name, kind = prop["name"], prop["type"]
        check = {"string": "typeof value === 'string'", "boolean": "typeof value === 'boolean'", "number": "typeof value === 'number' && Number.isFinite(value)", "integer": "typeof value === 'number' && Number.isInteger(value)"}.get(kind)
        if enum_name(kind):
            check = f"typeof value === 'string' && {json.dumps(ENUMS[enum_name(kind)])}.includes(value)"
        lines.append(f'    case "{prop["domain"]}:{name}":')
        components = ", ".join(literal(value, "typescript") for value in prop["components"])
        lines.append(f'      if (![{components}].includes(component)) return null;')
        conversion = f'{SPECIAL_TYPES[kind][3]}(value)' if kind in SPECIAL_TYPES else f'{check} ? value as {types[kind]} : {literal(prop["default"], "typescript")}'
        lines.append(f'      return {{properties: {{...current, {name}: {conversion}}}, update: "{prop["update"]}"}};')
    lines += ["    default: return null;", "  }", "}", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="fail when generated files are stale")
    parser.add_argument("--native-check", action="store_true", help="check Core, Swift and Kotlin without Web dependencies")
    args = parser.parse_args()
    if args.native_check and not args.check:
        parser.error("--native-check requires --check")
    if not args.native_check:
        subprocess.run(["node", str(ROOT / "tools/codegen/generate.cjs"), *(["--check"] if args.check else [])], check=True)
    components, properties = catalog()
    render_properties = [prop for prop in properties if prop.get("projection") != "input"]
    generated = {"core": core(properties, components), "core_components": core_components(components),
                 "core_enums": core_enums(),
                 "core_platform_components": core_platform_components(components, properties),
                 "core_types": core_types(components), "swift": swift(render_properties, components),
                 "kotlin": kotlin(render_properties, components), "typescript": typescript(properties),
                 "typescript_components": typescript_components(components, properties)}
    stale = []
    for language, path in OUTPUTS.items():
        if args.native_check and language.startswith("typescript"):
            continue
        content = generated[language]
        if language.startswith("typescript"):
            if not PRETTIER.exists():
                raise SystemExit("TypeScript generation requires npm ci in examples/web (Prettier)")
            result = subprocess.run(
                [str(PRETTIER), "--stdin-filepath", str(path), "--config", str(ROOT / ".prettierrc.json")],
                input=content, text=True, capture_output=True, check=True,
            )
            content = result.stdout
        if args.check:
            if not path.exists() or path.read_text() != content:
                stale.append(str(path.relative_to(ROOT)))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content)
    if stale:
        raise SystemExit("stale generated files: " + ", ".join(stale))


if __name__ == "__main__":
    main()
