import { controlColors, validateControlProperty } from './web_controls';
import { checkBoxColors, validateCheckBoxProperty } from './check_box_spec';
import { validateThemeTokens, type ThemeTokens } from './configuration';
import { compileExpression, type JSONValue } from './expression';
import { generatedComponent, generatedPlatformManifest } from './generated_components';
import { parseRichSpans } from './rich_spans';
import { generatedNodePropertyType } from './generated_node_properties';
import type { Mutation } from './node_store';
import { validateWebOverlayStyle, webOverlayStyleNames } from './overlay_style';

type ObjectValue = Record<string, JSONValue>;
const jsonObject = (v: JSONValue | undefined): v is ObjectValue =>
  v !== null && typeof v === 'object' && !Array.isArray(v);
type Definition = Record<string, any>;
type TreeNode = {
  id: string;
  type: string;
  props: ObjectValue;
  style: ObjectValue;
  event: string;
  children: TreeNode[];
};
export type HostAction = { type: string; params: ObjectValue; targetID: string; eventType: string };
type ActionStep = { type: string; params?: JSONValue; when?: JSONValue };
type EventBinding = {
  actions?: ActionStep[];
  id: string;
  name: string;
  params?: JSONValue;
  capture?: JSONValue;
  stop: boolean;
  captureStop: boolean;
  item?: JSONValue;
  index: number;
  props?: ObjectValue;
};
type PropertyBinding = {
  kind: 'property';
  id: string;
  domain: 'props' | 'style';
  name: string;
  source: JSONValue;
  reads: Set<string>;
  item?: JSONValue;
  index: number;
  componentProps?: ObjectValue;
  expected?: string;
  alias?: 'mode';
};
type StructuralBinding = { kind: 'structure'; id: string; reads: Set<string> };
type Binding = PropertyBinding | StructuralBinding;
const compatibilityProps: Record<string, Set<string>> = { Image: new Set(['src', 'mode']) };
const styleNames = new Set([
  ...webOverlayStyleNames,
  ...checkBoxColors,
  ...controlColors,
  'width',
  'height',
  'minWidth',
  'minHeight',
  'maxWidth',
  'maxHeight',
  'gap',
  'padding',
  'flexGrow',
  'flexShrink',
  'fontSize',
  'fontWeight',
  'maxLines',
  'aspectRatio',
  'backgroundColor',
  'color',
  'textAlign',
  'lineHeight',
  'letterSpacing',
  'borderRadius',
  'borderTopLeftRadius',
  'borderTopRightRadius',
  'borderBottomRightRadius',
  'borderBottomLeftRadius',
  'borderWidth',
  'borderTopWidth',
  'borderRightWidth',
  'borderBottomWidth',
  'borderLeftWidth',
  'borderColor',
  'borderTopColor',
  'borderRightColor',
  'borderBottomColor',
  'borderLeftColor',
  'borderStyle',
  'borderTopStyle',
  'borderRightStyle',
  'borderBottomStyle',
  'borderLeft',
  'borderRight',
  'borderTop',
  'borderBottom',
  'border',
  'boxShadow',
  'overflow',
]);
const textStyles = new Set(['fontSize', 'fontWeight', 'maxLines', 'color', 'textAlign', 'lineHeight', 'letterSpacing']);
const object = (v: unknown): v is Definition => v !== null && typeof v === 'object' && !Array.isArray(v);
const allowed = (v: Definition, names: string[]) => {
  for (const key of Object.keys(v)) if (!names.includes(key)) throw Error(`unsupported field: ${key}`);
};
const matches = (value: unknown, type: string) =>
  type === 'integer'
    ? Number.isInteger(value)
    : type === 'optionalNumber'
      ? typeof value === 'number' && Number.isFinite(value)
      : type === 'richSpans'
        ? parseRichSpans(value) !== null
        : type === 'array'
          ? Array.isArray(value)
          : type === 'object'
            ? object(value)
            : typeof value === type;
const validName = (s: string) => /^[A-Za-z_][A-Za-z_0-9]{0,63}$/.test(s);
const sourceOf = (v: JSONValue) => {
  if (typeof v !== 'string' || !v.startsWith('${')) return '';
  if (!v.endsWith('}') || v.length <= 3) throw Error('expression must occupy the entire value');
  return v.slice(2, -1);
};
const themeColorFields = new Set([
  ...checkBoxColors,
  ...controlColors,
  'color',
  'backgroundColor',
  'borderColor',
  'borderTopColor',
  'borderRightColor',
  'borderBottomColor',
  'borderLeftColor',
]);
const themeFontFields = new Set(['fontSize', 'fontWeight', 'lineHeight']);
type ThemeReference = { keys: string[]; path: string };
const themeReference = (path: readonly string[]): ThemeReference | undefined => {
  const color = path.length === 3 && path[0] === 'theme' && path[1] === 'color';
  const font = path.length === 4 && path[0] === 'theme' && path[1] === 'font' && themeFontFields.has(path[3]);
  if (!color && !font) return;
  return { keys: [...path], path: '/' + path.map(pointer).join('/') };
};
const same = (a: unknown, b: unknown) => a === b || JSON.stringify(a) === JSON.stringify(b);
const clone = <T>(v: T): T => structuredClone(v);
const pointer = (value: string) => value.replaceAll('~', '~0').replaceAll('/', '~1');
const dataReads = (reads: Set<string>) => {
  const result = new Set(reads);
  if ([...result].some((path) => path.startsWith('/data/'))) result.delete('/data');
  for (const ancestor of ['/theme', '/theme/color', '/theme/font'])
    if ([...result].some((path) => path.startsWith(ancestor + '/'))) result.delete(ancestor);
  result.delete('/item');
  return result;
};
const intersects = (read: string, changed: string) =>
  read === changed || read.startsWith(changed + '/') || changed.startsWith(read + '/');
function validateJson(v: unknown, depth = 0, count = { value: 0 }): void {
  if (++count.value > 10000 || depth > 32) throw Error('JSON budget exceeded');
  if (typeof v === 'number' && (!Number.isFinite(v) || (Number.isInteger(v) && !Number.isSafeInteger(v))))
    throw Error('invalid or unsafe number');
  if (Array.isArray(v)) v.forEach((x) => validateJson(x, depth + 1, count));
  else if (object(v)) Object.values(v).forEach((x) => validateJson(x, depth + 1, count));
}
function frame(node: TreeNode): any {
  const s = node.style,
    p = node.props;
  return {
    id: node.id,
    type: node.type,
    text: p.text ?? '',
    action: node.event,
    disabled: p.disabled ?? false,
    fontSize: s.fontSize ?? 15,
    fontWeight: s.fontWeight ?? 400,
    maxLines: s.maxLines ?? 0,
    style: {
      flexGrow: s.flexGrow ?? 0,
      flexShrink: s.flexShrink ?? 0,
      flexDirection: node.type === 'Row' ? 'row' : 'column',
      padding: s.padding ?? (node.type === 'Card' ? 16 : 0),
      gap: s.gap ?? 0,
      ...s,
    },
    children: node.children.map(frame),
    url: p.url ?? p.src,
    description: p.description,
    fit:
      p.fit ??
      ({ aspectFit: 'contain', aspectFill: 'cover', center: 'none' } as Record<string, string>)[String(p.mode)] ??
      'fill',
    placeholder: p.placeholder,
    props: p,
  };
}
function flatten(root: TreeNode): TreeNode[] {
  return [root, ...root.children.flatMap(flatten)];
}
function diff(old: TreeNode | null, next: TreeNode): Mutation[] {
  const operations: Mutation[] = [],
    before = new Map((old ? flatten(old) : []).map((n) => [n.id, n])),
    after = new Map(flatten(next).map((n) => [n.id, n]));
  // Detach only changed child lists. Property updates keep their DOM subtree mounted.
  const changedParents = new Set<string>();
  for (const parent of flatten(next)) {
    const prior = before.get(parent.id);
    if (
      !prior ||
      prior.type !== parent.type ||
      !same(
        prior.children.map((child) => [child.id, child.type]),
        parent.children.map((child) => [child.id, child.type]),
      )
    )
      changedParents.add(parent.id);
  }
  if (old)
    for (const parent of flatten(old))
      if (changedParents.has(parent.id) || !after.has(parent.id) || after.get(parent.id)!.type !== parent.type)
        for (const child of parent.children) operations.push({ op: 'remove', parent: parent.id, child: child.id });
  if (old && old.id !== next.id) operations.push({ op: 'root', id: '' });
  const deleteTree = (node: TreeNode) => {
    node.children.forEach(deleteTree);
    if (!after.has(node.id) || after.get(node.id)!.type !== node.type) operations.push({ op: 'delete', id: node.id });
  };
  if (old) deleteTree(old);
  for (const node of flatten(next)) {
    const prior = before.get(node.id),
      fresh = !prior || prior.type !== node.type;
    if (fresh) operations.push({ op: 'create', id: node.id, type: node.type });
    for (const domain of ['props', 'style'] as const) {
      const oldValues = fresh ? {} : prior![domain],
        newValues = node[domain];
      for (const key of Object.keys(oldValues))
        if (!Object.hasOwn(newValues, key))
          operations.push({ op: 'property', id: node.id, domain, name: key, remove: true });
      for (const [key, value] of Object.entries(newValues))
        if (!Object.hasOwn(oldValues, key) || !same(oldValues[key], value))
          operations.push({ op: 'property', id: node.id, domain, name: key, remove: false, value });
    }
    if (fresh || prior.event !== node.event) operations.push({ op: 'event', id: node.id, handle: node.event });
  }
  for (const parent of flatten(next))
    if (changedParents.has(parent.id))
      parent.children.forEach((child, index) =>
        operations.push({ op: 'insert', parent: parent.id, child: child.id, index }),
      );
  if (!old || old.id !== next.id) operations.push({ op: 'root', id: next.id });
  return operations;
}
export class TemplateAssembler {
  private definition: Definition | null = null;
  private state: ObjectValue = {};
  private theme: ThemeTokens = { color: {}, font: {} };
  private root: TreeNode | null = null;
  private themeReferences = new Map<string, ThemeReference>();
  private compiled = new Map<string, ReturnType<typeof compileExpression>>();
  private customs = new Map<
    string,
    { props: Record<string, string>; events: Set<string>; children: boolean; catalog: boolean }
  >();
  private events = new Map<string, EventBinding>();
  private handles = new Map<string, string>();
  private sequence = 0;
  private revision = 0;
  private bindings: Binding[] = [];
  private nodes = new Map<string, TreeNode>();
  private listFactories = new Map<string, Map<number, () => TreeNode>>();
  private listWindows = new Map<string, { first: number; count: number }>();
  private static nextInstance = 0;
  private readonly instance = ++TemplateAssembler.nextInstance;
  register(manifest: unknown) {
    if (this.definition) throw Error('register components before load');
    if (!object(manifest)) throw Error('expected object');
    allowed(manifest, ['name', 'props', 'children', 'events']);
    const name = manifest.name;
    if (
      typeof name !== 'string' ||
      !validName(name) ||
      name === 'Component' ||
      (generatedComponent(name)?.support !== 'platform' && !!generatedComponent(name)) ||
      this.customs.has(name)
    )
      throw Error('invalid custom component name');
    if (!object(manifest.props) || Object.keys(manifest.props).length > 64)
      throw Error('custom component props must be object (max 64)');
    if (manifest.children !== undefined && typeof manifest.children !== 'boolean')
      throw Error('custom component children must be boolean');
    const catalog = generatedPlatformManifest(name);
    const expected = catalog?.props;
    if (catalog && (manifest.children ?? false) !== catalog.children)
      throw Error(`catalog component children mismatch: ${name}`);
    if (
      expected &&
      (Object.keys(expected).length !== Object.keys(manifest.props).length ||
        Object.entries(manifest.props).some(([key, type]) => expected[key] !== type))
    )
      throw Error(`catalog component prop signature mismatch: ${name}`);
    for (const [key, type] of Object.entries(manifest.props))
      if (!validName(key) || !['string', 'number', 'boolean', 'object', 'array'].includes(type as string))
        throw Error('invalid custom prop definition');
    const events = new Set<string>();
    if (manifest.events !== undefined) {
      if (!Array.isArray(manifest.events) || manifest.events.length > 32)
        throw Error('custom component events must be array (max 32)');
      for (const entry of manifest.events) {
        if (typeof entry !== 'string' || !validName(entry)) throw Error('invalid custom event name');
        events.add(entry);
      }
    }
    this.customs.set(name, {
      props: manifest.props as Record<string, string>,
      events,
      children: catalog ? catalog.children : !!manifest.children,
      catalog: !!catalog,
    });
  }
  load(input: unknown): Mutation[] {
    validateJson(input);
    if (!object(input)) throw Error('expected object');
    allowed(input, ['template', 'data']);
    if (!object(input.template) || !object(input.data)) throw Error('load requires separate template and data');
    const compiled = new Map<string, ReturnType<typeof compileExpression>>();
    const themeReferences = new Map<string, ThemeReference>();
    const compile = (v: unknown, depth = 0): void => {
      if (depth > 32) throw Error('binding depth exceeded');
      if (typeof v === 'string') {
        const source = sourceOf(v as JSONValue);
        if (source && !compiled.has(source)) {
          if (compiled.size >= 256) throw Error('expression cache budget exceeded');
          const expression = compileExpression(source);
          compiled.set(source, expression);
          const reference = themeReference(expression.staticMemberPath);
          if (reference) themeReferences.set(source, reference);
        }
      } else if (Array.isArray(v)) v.forEach((x) => compile(x, depth + 1));
      else if (object(v)) Object.values(v).forEach((x) => compile(x, depth + 1));
    };
    compile(input.template);
    const previous = {
      definition: this.definition,
      state: this.state,
      compiled: this.compiled,
      themeReferences: this.themeReferences,
      root: this.root,
      events: this.events,
      handles: this.handles,
      sequence: this.sequence,
      bindings: this.bindings,
      nodes: this.nodes,
      listWindows: this.listWindows,
      listFactories: this.listFactories,
    };
    this.definition = clone(input.template);
    this.state = clone(input.data);
    this.compiled = compiled;
    this.themeReferences = themeReferences;
    this.listWindows = new Map();
    this.listFactories = new Map();
    try {
      const next = this.buildTree(false);
      const operations = diff(this.root, next);
      this.root = next;
      this.nodes = new Map(flatten(next).map((node) => [node.id, node]));
      this.revision++;
      return operations;
    } catch (e) {
      Object.assign(this, previous);
      throw e;
    }
  }
  setListWindow(id: string, first: number, count: number): Mutation[] {
    if (
      !this.root ||
      !Number.isSafeInteger(first) ||
      first < 0 ||
      !Number.isSafeInteger(count) ||
      count < 0 ||
      count > 32
    )
      throw Error('invalid virtual list window');
    const target = this.nodes.get(id);
    if (!target || target.type !== 'List' || target.props.virtualList !== true)
      throw Error(`unknown virtual list: ${id}`);
    const prior = this.listWindows.get(id);
    if (prior?.first === first && prior.count === count) return [];
    const previous = {
      listWindows: this.listWindows,
      listFactories: this.listFactories,
      events: this.events,
      handles: this.handles,
      sequence: this.sequence,
      bindings: this.bindings,
      nodes: this.nodes,
    };
    this.listWindows = new Map(this.listWindows);
    this.listWindows.set(id, { first, count });
    try {
      this.events = new Map(this.events);
      this.handles = new Map(this.handles);
      this.bindings = [...this.bindings];
      this.listFactories = new Map(this.listFactories);
      const factories = this.listFactories.get(id)!;
      const metadata = target.props.listItems as Array<{ id: string }>;
      const children: TreeNode[] = [];
      const retained = new Set<string>();
      for (let i = first; i < Math.min(factories.size, first + count); i++) {
        const key = metadata[i].id;
        retained.add(key);
        children.push(this.nodes.get(key) ?? factories.get(i)!());
      }
      if (count > 0)
        for (const child of target.children) {
          if (retained.size >= Math.min(32, count + 2)) break;
          if (!retained.has(child.id) && !flatten(child).some((node) => node.props.virtualList)) {
            retained.add(child.id);
            children.push(child);
          }
        }
      const keep = (key: string) =>
        !key.startsWith(id + '/') ||
        [...retained].some((root) => key.startsWith(root.slice(0, root.lastIndexOf('/') + 1)));
      this.bindings = this.bindings.filter((binding) => keep(binding.id));
      for (const [handle, binding] of this.events) if (!keep(binding.id)) this.events.delete(handle);
      for (const key of this.handles.keys()) if (!keep(key)) this.handles.delete(key);
      for (const key of this.listWindows.keys()) if (!keep(key)) this.listWindows.delete(key);
      for (const key of this.listFactories.keys()) if (!keep(key)) this.listFactories.delete(key);
      const replace = (node: TreeNode): TreeNode => {
        if (node === target)
          return { ...node, props: { ...node.props, windowFirst: first, windowCount: count }, children };
        const nextChildren = node.children.map(replace);
        return nextChildren.some((child, index) => child !== node.children[index])
          ? { ...node, children: nextChildren }
          : node;
      };
      const next = replace(this.root);
      const flat = flatten(next);
      if (flat.length > 1000) throw Error('template node budget exceeded');
      const operations = diff(this.root, next);
      this.root = next;
      this.nodes = new Map(flat.map((node) => [node.id, node]));
      this.revision++;
      return operations;
    } catch (error) {
      Object.assign(this, previous);
      throw error;
    }
  }
  update(patch: unknown): Mutation[] {
    if (!this.definition || !object(patch)) throw Error('data patch must be object on an active template instance');
    validateJson(patch);
    const changed = Object.keys(patch)
      .filter((key) => !same(this.state[key], patch[key]))
      .map((key) => '/data/' + pointer(key));
    return this.updateBindings({ ...this.state, ...clone(patch) }, changed);
  }
  updateTheme(snapshot: ThemeTokens): Mutation[] {
    validateThemeTokens(snapshot);
    const changed: string[] = [];
    for (const group of ['color', 'font'] as const) {
      const keys = new Set([...Object.keys(this.theme[group]), ...Object.keys(snapshot[group])]);
      for (const key of keys)
        if (!same(this.theme[group][key], snapshot[group][key])) changed.push('/theme/' + group + '/' + pointer(key));
    }
    if (!changed.length) return [];
    const previous = this.theme;
    this.theme = clone(snapshot);
    try {
      return this.definition ? this.updateBindings(this.state, changed) : [];
    } catch (error) {
      this.theme = previous;
      throw error;
    }
  }
  private updateBindings(nextState: ObjectValue, changed: string[]): Mutation[] {
    const previousState = this.state;
    const affected = this.bindings.filter((binding) =>
      changed.some((path) => [...binding.reads].some((read) => intersects(read, path))),
    );
    if (affected.some((binding) => binding.kind === 'structure')) {
      const previous = {
        state: this.state,
        events: this.events,
        handles: this.handles,
        sequence: this.sequence,
        bindings: this.bindings,
        nodes: this.nodes,
        listFactories: this.listFactories,
      };
      this.state = nextState;
      try {
        const structural = new Set(
          affected.filter((binding) => binding.kind === 'structure').map((binding) => binding.id),
        );
        const direct = new Set(affected.filter((binding) => binding.kind === 'property').map((binding) => binding.id));
        const rebuild = new Set<string>();
        const mark = (node: TreeNode, parents: string[], inside = false): void => {
          const structuralDescendant = inside || structural.has(node.id);
          if (structuralDescendant || direct.has(node.id)) {
            rebuild.add(node.id);
            parents.forEach((id) => rebuild.add(id));
          }
          node.children.forEach((child) => mark(child, [...parents, node.id], structuralDescendant));
        };
        if (this.root) mark(this.root, []);
        const next = this.buildTree(true, rebuild),
          operations = diff(this.root, next);
        this.root = next;
        this.nodes = new Map(flatten(next).map((node) => [node.id, node]));
        this.revision++;
        return operations;
      } catch (error) {
        Object.assign(this, previous);
        throw error;
      }
    }
    this.state = nextState;
    try {
      const updates: { binding: PropertyBinding; value: JSONValue; reads: Set<string> }[] = [];
      for (const binding of affected) {
        if (binding.kind !== 'property') continue;
        const reads = new Set<string>();
        const context = this.context(binding.item, binding.index, binding.componentProps);
        let value =
          binding.domain === 'style'
            ? this.evaluateProperty(binding.name, binding.source, context, reads)
            : this.evaluate(binding.source, context, 0, reads);
        validateControlProperty(this.nodes.get(binding.id)?.type ?? '', binding.domain, binding.name, value);
        validateCheckBoxProperty(this.nodes.get(binding.id)?.type ?? '', binding.domain, binding.name, value);
        if (binding.expected && !matches(value, binding.expected))
          throw Error(`${binding.id}.${binding.domain}.${binding.name} must be ${binding.expected}`);
        if (
          binding.domain === 'props' &&
          binding.name === 'value' &&
          this.nodes.get(binding.id)?.type === 'TextField' &&
          typeof value === 'string' &&
          /[\r\n]/.test(value)
        )
          throw Error('value must be single-line text');
        if (binding.domain === 'style' && typeof value === 'number' && !Number.isFinite(value))
          throw Error(`${binding.id}.style.${binding.name} invalid number`);
        if (binding.alias === 'mode')
          value =
            ({ aspectFit: 'contain', aspectFill: 'cover', center: 'none' } as Record<string, string>)[String(value)] ??
            'fill';
        updates.push({ binding, value, reads: dataReads(reads) });
      }
      const operations: Mutation[] = [];
      for (const { binding, value, reads } of updates) {
        const node = this.nodes.get(binding.id);
        if (!node) throw Error(`missing bound node: ${binding.id}`);
        if (!same(node[binding.domain][binding.name], value)) {
          node[binding.domain][binding.name] = value;
          operations.push({
            op: 'property',
            id: binding.id,
            domain: binding.domain,
            name: binding.name,
            remove: false,
            value,
          });
        }
        binding.reads = reads;
      }
      this.revision++;
      return operations;
    } catch (error) {
      this.state = previousState;
      throw error;
    }
  }
  dispatch(handle: string, payload: unknown = {}, hostAction?: (action: HostAction) => void): Mutation[] {
    if (!this.root) throw Error('no template loaded');
    let resolvedHandle = handle;
    if (handle.startsWith('custom:')) {
      const rest = handle.slice(7);
      const colon = rest.lastIndexOf(':');
      if (colon <= 0 || colon + 1 >= rest.length) throw Error('invalid custom event handle');
      const key = `${rest.slice(0, colon)}#${rest.slice(colon + 1)}`;
      const found = this.handles.get(key);
      if (!found) return [];
      resolvedHandle = found;
    }
    const binding = this.events.get(resolvedHandle);
    if (!binding) throw Error('stale, disabled or unknown event handle');
    if (!object(payload)) throw Error('event payload must be object');
    const path: TreeNode[] = [];
    const find = (node: TreeNode): boolean => {
      if (node.id === binding.id) {
        path.push(node);
        return true;
      }
      for (const child of node.children)
        if (find(child)) {
          path.push(node);
          return true;
        }
      return false;
    };
    if (!find(this.root)) throw Error('event target missing');
    if (path[0].type === 'Slider' && ['change', 'changeEnd'].includes(binding.name)) {
      if (path[0].props.disabled || typeof payload.value !== 'number' || !Number.isFinite(payload.value))
        throw Error('invalid slider event');
    } else if (path[0].type === 'Tabs' && binding.name === 'change') {
      if (typeof payload.index !== 'number' || !Number.isFinite(payload.index)) throw Error('invalid tabs index');
    } else if (binding.name === 'change') {
      if (path[0].props.disabled) throw Error('change target is disabled');
      if (typeof payload.checked !== 'boolean') throw Error('change payload.checked must be boolean');
      if (payload.indeterminate !== undefined && typeof payload.indeterminate !== 'boolean')
        throw Error('change payload.indeterminate must be boolean');
    }
    if (binding.name === 'input') {
      if (path[0].props.disabled || path[0].props.readOnly) throw Error('input target is disabled or read-only');
      if (typeof payload.value !== 'string') throw Error('input payload.value must be string');
    }
    if (
      ['press', 'input', 'change', 'changeEnd'].includes(binding.name) &&
      path.some((node) => node.style.display === 'none')
    )
      throw Error('event target is hidden');
    const merged: ObjectValue = {};
    let stopped = false;
    const invoke = (node: TreeNode, capture: boolean, phase: string) => {
      const listener = this.events.get(node.event);
      if (!listener || node.props.disabled) return false;
      const params = capture ? listener.capture : listener.params;
      if (params) {
        const event = {
          type: listener.name,
          payload: payload as JSONValue,
          target: binding.id,
          currentTarget: node.id,
          phase,
        };
        const context = this.context(listener.item, listener.index, listener.props, event as JSONValue);
        const value = this.evaluate(params, context);
        if (!object(value)) throw Error('event params must evaluate to object');
        Object.assign(merged, value);
      }
      return capture ? listener.captureStop : listener.stop;
    };
    if (binding.name === 'press') {
      for (const node of [...path].reverse().slice(0, -1)) if (!stopped) stopped = invoke(node, true, 'capture');
      if (!stopped) {
        const captureStop = invoke(path[0], true, 'target');
        stopped = invoke(path[0], false, 'target') || captureStop;
      }
      for (const node of path.slice(1)) if (!stopped) stopped = invoke(node, false, 'bubble');
    } else {
      const event = {
        type: binding.name,
        payload: payload as JSONValue,
        target: binding.id,
        currentTarget: binding.id,
        phase: 'target',
      };
      if (binding.actions) {
        const host: HostAction[] = [];
        for (const step of binding.actions) {
          const context = this.context(binding.item, binding.index, binding.props, event);
          context.data = { ...this.state, ...merged };
          if (step.when !== undefined) {
            const run = this.evaluate(step.when, context);
            if (typeof run !== 'boolean') throw Error('when must evaluate to boolean');
            if (!run) continue;
          }
          const params = this.evaluate(step.params ?? {}, context);
          if (!jsonObject(params)) throw Error('action params must evaluate to object');
          if (step.type === 'setState') Object.assign(merged, params);
          else if (step.type === 'editList') {
            if (typeof params.field !== 'string') throw Error('list edit requires a field');
            const rows = context.data[params.field];
            const row = params.replace ?? params.insert;
            if (
              !Array.isArray(rows) ||
              !jsonObject(row) ||
              typeof row.key !== 'string' ||
              !row.key ||
              (params.replace !== undefined) === (params.insert !== undefined)
            )
              throw Error('invalid list edit');
            const result = rows.slice();
            const index = rows.findIndex((entry) => jsonObject(entry) && entry.key === row.key);
            if (params.replace !== undefined) {
              if (index < 0 || params.before !== undefined) throw Error('invalid row replacement');
              result[index] = row;
            } else {
              const before =
                params.before === undefined
                  ? result.length
                  : result.findIndex((entry) => jsonObject(entry) && entry.key === params.before);
              if (index >= 0 || before < 0) throw Error('invalid row insertion');
              result.splice(before, 0, row);
            }
            merged[params.field] = result;
          } else host.push({ type: step.type, params, targetID: binding.id, eventType: binding.name });
        }
        const delta = Object.keys(merged).length ? this.update(merged) : [];
        for (const record of host) hostAction?.(record);
        return delta;
      }
      const value = this.evaluate(
        binding.params!,
        this.context(binding.item, binding.index, binding.props, event as JSONValue),
      );
      if (!object(value)) throw Error('event params must evaluate to object');
      Object.assign(merged, value);
    }
    return Object.keys(merged).length ? this.update(merged) : [];
  }
  snapshot() {
    if (!this.root) throw Error('no template loaded');
    return { revision: this.revision, root: frame(this.root), nodes: flatten(this.root).map(frame) };
  }
  private context(item?: JSONValue, index = 0, props?: ObjectValue, event?: JSONValue): Record<string, JSONValue> {
    const context: Record<string, JSONValue> = props ? { props } : { data: this.state };
    context.theme = this.theme as unknown as JSONValue;
    if (item !== undefined) {
      context.item = item;
      context.index = index;
    }
    if (event !== undefined) context.event = event;
    return context;
  }
  private evaluateProperty(
    name: string,
    value: JSONValue,
    context: Record<string, JSONValue>,
    reads: Set<string>,
  ): JSONValue {
    const color = themeColorFields.has(name);
    if (color || themeFontFields.has(name)) {
      const reference = this.themeReferences.get(sourceOf(value));
      if (reference && reference.keys[1] === (color ? 'color' : 'font')) {
        let current: JSONValue = context;
        for (const key of reference.keys) {
          if (!object(current) || !Object.hasOwn(current, key)) throw Error(`MissingError: ${reference.path}`);
          current = (current as ObjectValue)[key];
        }
        reads.add(reference.path);
        return clone(current);
      }
    }
    return validateWebOverlayStyle(name, this.evaluate(value, context, 0, reads));
  }
  private evaluate(value: JSONValue, context: Record<string, JSONValue>, depth = 0, reads?: Set<string>): JSONValue {
    if (depth > 32) throw Error('binding depth exceeded');
    const source = sourceOf(value);
    if (source) {
      const compiled = this.compiled.get(source);
      if (!compiled) throw Error('expression not compiled');
      const result = compiled(context);
      for (const path of result.reads) reads?.add(path);
      return result.value;
    }
    if (typeof value === 'string') return value.startsWith('$${') && value.endsWith('}') ? value.slice(1) : value;
    if (Array.isArray(value)) return value.map((v) => this.evaluate(v, context, depth + 1, reads));
    if (object(value))
      return Object.fromEntries(
        Object.entries(value).map(([k, v]) => [k, this.evaluate(v, context, depth + 1, reads)]),
      );
    return value;
  }
  private buildTree(preserve: boolean, rebuild?: Set<string>): TreeNode {
    const definition = this.definition!;
    allowed(definition, ['root', 'components']);
    if (!object(definition.root)) throw Error('template.root and object data required');
    const components = definition.components;
    if (components !== undefined && !object(components)) throw Error('template.components must be object');
    if (components)
      for (const name of Object.keys(components))
        if (generatedComponent(name) || this.customs.has(name))
          throw Error(`invalid composite component name: ${name}`);
    let previous = preserve ? new Map(this.handles) : new Map<string, string>();
    const priorEvents = this.events,
      priorBindings = this.bindings;
    this.events = new Map();
    this.handles = new Map();
    this.bindings = [];
    this.listFactories = new Map(this.listFactories);
    const ids = new Set<string>();
    const reuse = (id: string): TreeNode | null => {
      const node = rebuild && !rebuild.has(id) ? this.nodes.get(id) : undefined;
      if (!node) return null;
      const reusedIds = new Set<string>();
      const visit = (current: TreeNode) => {
        if (ids.has(current.id)) throw Error('duplicate node id');
        ids.add(current.id);
        reusedIds.add(current.id);
        for (const child of current.children) visit(child);
      };
      visit(node);
      for (const binding of priorBindings) if (reusedIds.has(binding.id)) this.bindings.push(binding);
      for (const [handle, binding] of priorEvents) if (reusedIds.has(binding.id)) this.events.set(handle, binding);
      for (const [key, handle] of previous)
        if ([...reusedIds].some((id) => key === id || key === id + '#load' || key === id + '#error'))
          this.handles.set(key, handle);
      return node;
    };
    const build = (
      def: Definition,
      prefix = '',
      item?: JSONValue,
      index = 0,
      componentProps?: ObjectValue,
      stack: string[] = [],
      depth = 0,
      tabPage = false,
    ): TreeNode => {
      if (depth > 32 || ids.size >= 1000) throw Error('template node budget exceeded');
      if (!object(def)) throw Error('expected object');
      const type = def.type,
        local = def.id;
      if (typeof local !== 'string' || !local || local.includes('/'))
        throw Error('node id must be nonempty and contain no slash');
      if (type === 'Component') {
        allowed(def, ['id', 'type', 'component', 'props', 'style']);
        const name = def.component,
          source = components?.[name];
        if (!object(source)) throw Error(`unknown composite component: ${name}`);
        if (stack.includes(name)) throw Error(`recursive composite component: ${name}`);
        const compositeRootId = prefix + local + '/' + source.root?.id;
        const cached = reuse(compositeRootId);
        if (cached) return cached;
        const values: ObjectValue = {},
          parameters = source.props ?? {};
        if (!object(parameters) || !object(def.props)) throw Error('component props must be object');
        for (const [key, expected] of Object.entries(parameters)) {
          if (!Object.hasOwn(def.props, key)) throw Error(`missing component prop: ${name}.${key}`);
          const reads = new Set<string>();
          const value = this.evaluate(def.props[key], this.context(item, index, componentProps), 0, reads);
          if (dataReads(reads).size)
            this.bindings.push({ kind: 'structure', id: compositeRootId, reads: dataReads(reads) });
          if (!matches(value, String(expected))) throw Error(`component prop ${name}.${key} must be ${expected}`);
          values[key] = value;
        }
        for (const key of Object.keys(def.props))
          if (!Object.hasOwn(parameters, key)) throw Error(`unknown component prop: ${name}.${key}`);
        const root = build(
          source.root,
          prefix + local + '/',
          item,
          index,
          values,
          [...stack, name],
          depth + 1,
          tabPage,
        );
        if (def.style) {
          for (const [key, raw] of Object.entries(def.style)) {
            if (!styleNames.has(key)) throw Error(`component root style.${key} is unsupported`);
            const reads = new Set<string>();
            root.style[key] = this.evaluateProperty(
              key,
              raw as JSONValue,
              this.context(item, index, componentProps),
              reads,
            );
            if (dataReads(reads).size) this.bindings.push({ kind: 'structure', id: root.id, reads: dataReads(reads) });
          }
        }
        return root;
      }
      allowed(def, ['id', 'type', 'props', 'style', 'events', 'children', 'template', 'cells']);
      const id = prefix + local;
      const cached = reuse(id);
      if (cached) return cached;
      if (ids.has(id)) throw Error('duplicate node id');
      ids.add(id);
      const component = generatedComponent(type);
      if (component?.support === 'placeholder') throw Error(`component not implemented: ${type}`);
      if ((!component || component.support === 'platform') && !this.customs.has(type))
        throw Error(`unsupported component: ${type}`);
      for (const field of ['template', 'cells'])
        if (def[field] !== undefined && !component?.nodeFields.includes(field))
          throw Error(`${field} is only supported on List`);
      const props: ObjectValue = {},
        style: ObjectValue = {},
        context = this.context(item, index, componentProps);
      let items: JSONValue | undefined;
      if (def.props !== undefined) {
        if (!object(def.props)) throw Error(`${id}.props must be object`);
        for (const [key, raw] of Object.entries(def.props)) {
          const generated = generatedNodePropertyType(type, 'props', key),
            expected =
              this.customs.get(type)?.props[key] ??
              generated ??
              (key === 'src' || key === 'mode' ? 'string' : undefined);
          if (this.customs.has(type)) {
            if (!expected) throw Error(`${id}.props.${key} is unsupported`);
          } else if (
            key === 'loadAction' ||
            key === 'errorAction' ||
            key === 'inputAction' ||
            key === 'changeAction' ||
            key === 'changeEndAction' ||
            (!generated && !compatibilityProps[type]?.has(key))
          )
            throw Error(`${id}.props.${key} is unsupported`);
          const reads = new Set<string>();
          const value = this.evaluate(raw as JSONValue, context, 0, reads);
          if (dataReads(reads).size)
            this.bindings.push(
              key === 'items' || key === 'disabled'
                ? { kind: 'structure', id, reads: dataReads(reads) }
                : {
                    kind: 'property',
                    id,
                    domain: 'props',
                    name: key === 'src' ? 'url' : key === 'mode' ? 'fit' : key,
                    source: raw as JSONValue,
                    reads: dataReads(reads),
                    item,
                    index,
                    componentProps,
                    expected: expected ?? undefined,
                    ...(key === 'mode' ? { alias: 'mode' as const } : {}),
                  },
            );
          validateControlProperty(type, 'props', key, value);
          validateCheckBoxProperty(type, 'props', key, value);
          if (expected && !matches(value, expected)) throw Error(`${id}.props.${key} must be ${expected}`);
          if (key === 'items') items = value;
          else if (key === 'mode')
            props.fit =
              ({ aspectFit: 'contain', aspectFill: 'cover', center: 'none' } as Record<string, string>)[
                String(value)
              ] ?? 'fill';
          else if (key === 'src') props.url = value;
          else props[key] = value;
        }
      }
      if (type === 'RichText' && !Array.isArray(props.spans)) throw Error(id + '.props.spans is required');
      if ((type === 'Text' || type === 'Button') && typeof props.text !== 'string')
        throw Error(`${id}.props.text is required`);
      if (type === 'TextField' && typeof props.value === 'string' && /[\r\n]/.test(props.value))
        throw Error('value must be single-line text');
      if (type === 'Image' && typeof props.url !== 'string') throw Error(`${id}.props.url or src is required`);
      if (type === 'Image' && def.props?.url !== undefined && def.props?.src !== undefined)
        throw Error(`${id}.props has duplicate image aliases`);
      style.position = 'relative';
      style.flexShrink = 0;
      style.flexDirection = type === 'Row' ? 'row' : 'column';
      if (type === 'Divider' && props.axis !== undefined && props.orientation !== undefined)
        throw Error('duplicate divider axis');
      if (type === 'Switch') {
        style.width = 51;
        style.height = 32;
      }
      if (type === 'Slider') style.height = 32;
      if (type === 'CheckBox') {
        style.width = 20;
        style.height = 20;
      }
      if (type === 'Button') style.height = 44;
      if (type === 'Card') style.padding = 16;
      if (def.style !== undefined) {
        if (!object(def.style)) throw Error(`${id}.style must be object`);
        for (const [key, raw] of Object.entries(def.style)) {
          if (
            (!styleNames.has(key) && !(type === 'Tabs' && generatedNodePropertyType(type, 'style', key))) ||
            (!['Text', 'RichText', 'Button'].includes(type) &&
              textStyles.has(key) &&
              !(type === 'TextField' && generatedNodePropertyType(type, 'style', key)))
          )
            throw Error(`${id}.style.${key} is unsupported`);
          const reads = new Set<string>();
          const value = this.evaluateProperty(key, raw as JSONValue, context, reads);
          validateControlProperty(type, 'style', key, value);
          validateCheckBoxProperty(type, 'style', key, value);
          if (dataReads(reads).size)
            this.bindings.push({
              kind: 'property',
              id,
              domain: 'style',
              name: key,
              source: raw as JSONValue,
              reads: dataReads(reads),
              item,
              index,
              componentProps,
            });
          if (typeof value === 'number' && !Number.isFinite(value)) throw Error(`${id}.style.${key} invalid number`);
          style[key] = value;
        }
      }
      let event = '';
      if (def.events !== undefined) {
        if (!object(def.events)) throw Error('expected object');
        const customDef = this.customs.get(type);
        const allowedEvents = customDef
          ? ['press', ...customDef.events]
          : ['press', 'load', 'error', 'input', 'change', 'changeEnd'];
        allowed(def.events, allowedEvents);
        for (const name of Object.keys(def.events)) {
          const action = def.events[name];
          if (!action) continue;
          if (!customDef) {
            if (
              (['CheckBox', 'Switch', 'Slider'].includes(type) && !['change', 'changeEnd'].includes(name)) ||
              (name === 'change' && !['CheckBox', 'Switch', 'Slider', 'Tabs'].includes(type)) ||
              (name === 'changeEnd' && type !== 'Slider')
            )
              throw Error(`${id}.events.${name} is unsupported`);
            if ((name === 'input' && type !== 'TextField') || (['load', 'error'].includes(name) && type !== 'Image'))
              throw Error(`${id}.events.${name} is unsupported`);
          }
          if (!object(action)) throw Error('expected object');
          allowed(
            action,
            name === 'press' ? ['action', 'params', 'capture', 'stopPropagation'] : ['action', 'params', 'actions'],
          );
          if (action.action !== undefined && action.action !== 'set')
            throw Error(`${name} requires set action and params`);
          if (action.actions !== undefined) {
            if (!Array.isArray(action.actions) || action.params !== undefined || action.action !== undefined)
              throw Error('invalid action chain');
            for (const step of action.actions) {
              if (!object(step) || typeof step.type !== 'string' || !step.type) throw Error('invalid action step');
              allowed(step, ['type', 'params', 'when']);
            }
          }
          if (!action.actions && !action.params && !action.capture)
            throw Error(`${name} requires set action and params`);
          const key = id + (name === 'press' ? '' : '#' + name),
            handle = previous.get(key) ?? `${this.instance}:${++this.sequence}`;
          this.handles.set(key, handle);
          const binding: EventBinding = {
            id,
            name,
            params: action.params,
            actions: action.actions,
            capture: action.capture?.params,
            stop: !!action.stopPropagation,
            captureStop: !!action.capture?.stopPropagation,
            item,
            index,
            props: componentProps,
          };
          if (!props.disabled || name !== 'press') this.events.set(handle, binding);
          if (name === 'press') event = handle;
          else if (!customDef)
            props[
              name === 'changeEnd'
                ? 'changeEndAction'
                : name === 'change'
                  ? 'changeAction'
                  : name === 'input'
                    ? 'inputAction'
                    : name === 'load'
                      ? 'loadAction'
                      : 'errorAction'
            ] = handle;
        }
      }
      const node: TreeNode = { id, type, props, style, event, children: [] };
      if (type === 'Scroll') {
        if (props.orientation !== undefined && !['vertical', 'horizontal'].includes(String(props.orientation)))
          throw Error(`${id}.props.orientation must be vertical or horizontal`);
        style.flexDirection = props.orientation === 'horizontal' ? 'row' : 'column';
        if (!Array.isArray(def.children) || def.children.length !== 1)
          throw Error('Scroll requires exactly one content child');
      }
      if (type === 'List') {
        if (props.orientation !== undefined && !['vertical', 'horizontal'].includes(String(props.orientation)))
          throw Error(`${id}.props.orientation must be vertical or horizontal`);
        style.flexDirection = props.orientation === 'horizontal' ? 'row' : 'column';
        const hasTemplate = def.template !== undefined;
        const hasCells = def.cells !== undefined;
        // Page lists request their first cells when the pager exposes their viewport.
        const window = this.listWindows.get(id) ?? { first: 0, count: tabPage ? 0 : item !== undefined ? 4 : 16 };
        if (hasCells) {
          node.props.virtualList = true;
          node.props.windowFirst = window.first;
          node.props.windowCount = window.count;
          node.props.listItems = [];
        }
        if (!Array.isArray(items) || hasTemplate === hasCells || def.children)
          throw Error('List requires props.items and exactly one of template or cells, no children');
        if (hasCells && (!object(def.cells) || !Object.keys(def.cells).length || Object.keys(def.cells).length > 64))
          throw Error('List cells must be a nonempty object (max 64)');
        if (items.length > (hasCells ? 10000 : 100)) throw Error('List items exceed budget');
        if (hasCells) this.listFactories.set(id, new Map());
        const keys = new Set<string>();
        for (let i = 0; i < items.length; i++) {
          const row = items[i];
          if (!object(row)) throw Error('list item must be object');
          const key = (row as Record<string, JSONValue>)[hasCells ? 'key' : 'id'];
          if (typeof key !== 'string' || !key || key.includes('/'))
            throw Error('item key must be nonempty string without slash');
          if (keys.has(key)) throw Error(`duplicate list item key: ${key}`);
          keys.add(key);
          if (hasTemplate) {
            node.children.push(build(def.template, id + '/' + key + '/', row, i, componentProps, stack, depth + 1));
            continue;
          }
          const cellType = (row as ObjectValue).type;
          if (typeof cellType !== 'string' || !cellType || cellType.includes('/'))
            throw Error('list item type must be nonempty string without slash');
          const cell = def.cells[cellType];
          if (!object(cell)) throw Error(`unknown list cell type: ${cellType}`);
          allowed(cell, ['component', 'props']);
          const componentName = cell.component;
          const source = components?.[componentName];
          if (!object(source)) throw Error(`unknown composite component: ${componentName}`);
          const cellPrefix = id + '/' + key + '/' + cellType + '/cell/';
          const listItems = (node.props.listItems ??= []) as JSONValue[];
          listItems.push({
            id: cellPrefix + source.root?.id,
            key,
            type: cellType,
            estimatedHeight: typeof source.root?.style?.height === 'number' ? source.root.style.height : 44,
            estimatedWidth: typeof source.root?.style?.width === 'number' ? source.root.style.width : 44,
          });
          const createCell = (): TreeNode => {
            if (stack.includes(componentName)) throw Error(`recursive composite component: ${componentName}`);
            const supplied = cell.props ?? {};
            if (!object(supplied)) throw Error('component props must be object');
            const parameters = source.props ?? {};
            if (!object(parameters)) throw Error('component props must be object');
            const values: ObjectValue = {};
            for (const [name, expected] of Object.entries(parameters)) {
              if (!Object.hasOwn(supplied, name)) throw Error(`missing component prop: ${componentName}.${name}`);
              const reads = new Set<string>();
              const value = this.evaluate(supplied[name], this.context(row, i, componentProps), 0, reads);
              if (dataReads(reads).size)
                this.bindings.push({ kind: 'structure', id: cellPrefix + source.root?.id, reads: dataReads(reads) });
              if (!matches(value, String(expected)))
                throw Error(`component prop ${componentName}.${name} must be ${expected}`);
              values[name] = value;
            }
            for (const name of Object.keys(supplied))
              if (!Object.hasOwn(parameters, name)) throw Error(`unknown component prop: ${componentName}.${name}`);
            return build(source.root, cellPrefix, row, i, values, [...stack, componentName], depth + 1);
          };
          const factories = this.listFactories.get(id)!;
          factories.set(i, () => {
            ids.clear();
            previous = new Map(this.handles);
            return createCell();
          });
          if (i >= window.first && i - window.first < window.count) node.children.push(createCell());
        }
      } else {
        if (def.template) throw Error('template is only supported on List');
        if (def.cells) throw Error('cells is only supported on List');
        if (def.children) {
          if (!Array.isArray(def.children) || !(component?.children || this.customs.get(type)?.children))
            throw Error('invalid children');
          for (const child of def.children)
            node.children.push(build(child, prefix, item, index, componentProps, stack, depth + 1, type === 'Tabs'));
        }
        if (type === 'Card' && node.children.length !== 1) throw Error(`${id} Card requires exactly one child`);
      }
      return node;
    };
    return build(definition.root);
  }
}
