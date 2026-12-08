// Project the JSON input catalog. Native render types alone omit layout and input-only fields.
import { readFileSync } from 'node:fs';

const read = (path) => readFileSync(new URL('../../../' + path, import.meta.url), 'utf8');
const model = JSON.parse(read('catalog/generated-type-model.json'));
const core = read('core/component/property_catalog.cc');
const definitions = read('core/component/generated_components.inc');
const support = new Map();
for (const [, id, condition] of read('core/component/generated_property_support.inc').matchAll(
  /case PropertyId::k(\w+):\s*return ([^;]+);/g,
)) {
  support.set(id, new Set(Array.from(condition.matchAll(/ComponentType::k(\w+)/g), (m) => m[1])));
}
const properties = [
  ...core.matchAll(
    /PropertyDefinition\{PropertyId::k(\w+),\s*"([^"]+)",\s*PropertyDomain::k(Props|Style),\s*PropertyValueType::k(\w+)/g,
  ),
];
if (properties.length !== core.split('PropertyDefinition{').length - 1)
  throw Error('Unrecognized Core property definition');

const types = {
  Number: 'number',
  Length: 'number',
  AspectRatio: 'number',
  LetterSpacing: 'number',
  Offset: 'number',
  MaxLines: 'number',
  LineHeight: 'number',
  Opacity: 'number',
  FontSize: 'number',
  FontWeight: 'number',
  Boolean: 'boolean',
  Color: 'string',
  String: 'string',
  BorderShorthand: 'string',
  Dimension: "number | 'auto'",
  Overflow: "'hidden' | 'visible'",
  Display: "'flex' | 'none'",
  Position: "'relative' | 'absolute'",
  ImageMode: "'scaleToFill' | 'aspectFit' | 'aspectFill' | 'center'",
  ImageFit: "'fill' | 'contain' | 'cover' | 'none' | 'scaleDown'",
  TextAlign: "'left' | 'center' | 'right'",
  CornerRadius: 'Radius',
  RadiusShorthand: 'Sides<Radius>',
  BorderWidths: 'Sides<number>',
  BorderColors: 'Sides<string>',
  BorderStyles: 'Sides<BorderStyle>',
  BorderStyle: 'BorderStyle',
  BoxShadow: 'readonly (readonly [number, number, number, number, 0 | 1, string])[]',
};
export const catalog = new Map();
for (const [, name, children] of definitions.matchAll(
  /ComponentDefinition\{ComponentType::k\w+, "(\w+)", (true|false),\s*ComponentSupport::kImplemented\}/g,
)) {
  const groups = model.components[name].groups.map((group) => model.groups[group]);
  const entry = { props: {}, style: {}, events: {}, children: children === 'true' };
  for (const [, id, key, domain, kind] of properties) {
    if (support.has(id) ? !support.get(id).has(name) : ['Src', 'Mode'].includes(id) && name !== 'Image') continue;
    const field = groups.map((group) => group[domain.toLowerCase()]?.[key]).find(Boolean);
    let type = types[kind];
    if (kind === 'Array')
      type = field?.type === 'richSpans' ? 'readonly RichSpan[]' : key === 'items' ? 'readonly T[]' : null;
    if (['axis', 'orientation'].includes(key)) type = "'vertical' | 'horizontal'";
    if (key === 'shape') type = "'circle' | 'square'";
    if (!type) throw Error('Unknown input type for ' + name + '.' + key);
    entry[domain.toLowerCase()][key] = type;
  }
  if (!['CheckBox', 'Switch', 'Slider'].includes(name)) {
    for (const event of ['Press', 'LongPress']) {
      entry.events['on' + event] = entry.events['on' + event + 'Capture'] = 'GestureConfig';
    }
  }
  // Transport handle properties in the render model correspond to listener inputs.
  for (const group of groups) {
    for (const key of Object.keys(group.props ?? {})) {
      if (!key.endsWith('Action')) continue;
      const event = key.slice(0, -'Action'.length);
      if (!core.includes('{"' + event + '", EventPayloadType::kObject}')) throw Error('Unknown event: ' + event);
      entry.events['on' + event[0].toUpperCase() + event.slice(1)] = 'EventConfig';
    }
  }
  catalog.set(name, entry);
}
