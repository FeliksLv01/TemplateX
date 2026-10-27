type JSONValue = null | boolean | number | string | JSONValue[] | { [key: string]: JSONValue };
type RecordValue = Record<string, any>;
const styledCatalog = 'urn:templatex:a2ui:catalog:styled:v1';
const catalog = 'https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json';
const object = (value: unknown): value is RecordValue =>
  value !== null && typeof value === 'object' && !Array.isArray(value);
const required = (value: RecordValue, key: string): string => {
  if (typeof value[key] !== 'string' || !value[key]) throw Error(`missing or invalid ${key}`);
  return value[key];
};
const keys = (value: unknown, allowed: string[]) => {
  if (!object(value)) throw Error('expected object');
  for (const key of Object.keys(value)) if (!allowed.includes(key)) throw Error(`unsupported field: ${key}`);
};
const clone = <T>(value: T): T => structuredClone(value);
const pointer = (path: string): string[] => {
  if (!path.startsWith('/')) throw Error('invalid data path');
  return path === '/'
    ? []
    : path
        .slice(1)
        .split('/')
        .map((segment) => segment.replace(/~[01]/g, (escape) => (escape === '~0' ? '~' : '/')));
};
function at(value: unknown, path: string): any {
  let current: any = value;
  for (const part of pointer(path)) {
    if (current === null || current === undefined) return undefined;
    current = current[part];
  }
  return current;
}
function assign(root: RecordValue, path: string, value: unknown): RecordValue {
  const parts = pointer(path);
  if (!parts.length) {
    if (value !== undefined && !object(value)) throw Error('demo root data must be an object');
    return clone(value ?? {});
  }
  let current: any = root;
  for (let index = 0; index < parts.length - 1; index++) {
    const part = parts[index];
    if (!object(current[part]) && !Array.isArray(current[part]))
      current[part] = /^\d+$/.test(parts[index + 1]) ? [] : {};
    current = current[part];
  }
  const key = parts.at(-1)!;
  if (value === undefined) {
    if (Array.isArray(current) && /^\d+$/.test(key)) current.splice(Number(key), 1);
    else delete current[key];
  } else current[key] = clone(value);
  return root;
}
function validateComponent(value: unknown, styled = false): asserts value is RecordValue {
  if (!object(value)) throw Error('expected object');
  if ('backgroundColor' in value || 'color' in value) {
    if (!styled) throw Error('color fields require TemplateX Styled Catalog');
    for (const name of ['backgroundColor', 'color'])
      if (name in value) {
        if (name === 'color' && value.component !== 'Text') throw Error('color is supported on Text only');
        if (typeof value[name] !== 'string' || !/^#[0-9a-fA-F]{6}([0-9a-fA-F]{2})?$/.test(value[name]))
          throw Error('color must be #RRGGBB or #RRGGBBAA');
      }
    const base = { ...value };
    delete base.backgroundColor;
    delete base.color;
    validateComponent(base);
    return;
  }
  const id = required(value, 'id'),
    type = required(value, 'component');
  if (id.length > 128 || id.includes('/') || id.startsWith('__a2ui_')) throw Error('invalid component ID');
  const fields: Record<string, string[]> = {
    Column: ['children', 'direction', 'weight', 'justify', 'align'],
    Row: ['children', 'direction', 'weight', 'justify', 'align'],
    List: ['children', 'direction', 'weight', 'justify', 'align'],
    Card: ['child', 'weight'],
    Text: ['text', 'variant', 'weight'],
    Image: ['url', 'description', 'fit', 'variant', 'weight'],
    Button: ['child', 'action', 'variant', 'weight'],
  };
  if (!fields[type]) throw Error(`unsupported A2UI demo component: ${type}`);
  keys(value, ['id', 'component', ...fields[type]]);
  if (['Column', 'Row', 'List'].includes(type)) {
    if (!Array.isArray(value.children) && !object(value.children)) throw Error(`${type} requires children`);
    if (object(value.children)) {
      keys(value.children, ['path', 'componentId']);
      required(value.children, 'path');
      required(value.children, 'componentId');
    }
  }
  if (type === 'Card' || type === 'Button') required(value, 'child');
  if (type === 'Text' && value.text === undefined) throw Error('Text requires text');
  if (type === 'Image' && value.url === undefined) throw Error('Image requires url');
  if (type === 'Button') {
    keys(value.action, ['event']);
    keys(value.action.event, ['name', 'context']);
    required(value.action.event, 'name');
  }
}
export class A2UIAdapter {
  private id = '';
  private catalogId = '';
  private components = new Map<string, RecordValue>();
  private data: RecordValue = {};
  private actions = new Map<string, { componentId: string; scopePath: string }>();
  apply(message: unknown): {
    ready?: boolean;
    pending?: boolean;
    missing?: string[];
    deleted?: boolean;
    templateInput?: unknown;
  } {
    if (!object(message)) throw Error('invalid A2UI JSON');
    if (message.version !== 'v0.9.1') throw Error('expected A2UI v0.9.1');
    const kinds = ['createSurface', 'updateComponents', 'updateDataModel', 'deleteSurface'].filter((key) =>
      object(message[key]),
    );
    if (kinds.length !== 1) throw Error('expected exactly one A2UI message type');
    const kind = kinds[0],
      body = message[kind];
    keys(message, ['version', kind]);
    const id = required(body, 'surfaceId');
    const previous = {
      id: this.id,
      catalogId: this.catalogId,
      components: new Map(this.components),
      data: clone(this.data),
      actions: new Map(this.actions),
    };
    try {
      if (kind === 'createSurface') {
        keys(body, ['surfaceId', 'catalogId', 'sendDataModel']);
        if (body.catalogId !== catalog && body.catalogId !== styledCatalog) throw Error('unsupported A2UI Catalog');
        if (body.sendDataModel) throw Error('sendDataModel is not supported by this host');
        if (this.id) throw Error('surface already exists');
        this.id = id;
        this.catalogId = body.catalogId;
        this.components.clear();
        this.actions.clear();
        this.data = {};
      } else {
        if (!this.id || id !== this.id) throw Error('unknown surfaceId');
        if (kind === 'deleteSurface') {
          keys(body, ['surfaceId']);
          this.id = '';
          this.components.clear();
          this.actions.clear();
          this.data = {};
          return { deleted: true };
        }
        if (kind === 'updateComponents') {
          keys(body, ['surfaceId', 'components']);
          if (!Array.isArray(body.components) || !body.components.length || body.components.length > 1000)
            throw Error('invalid components array');
          const seen = new Set<string>();
          for (const component of body.components) {
            validateComponent(component, this.catalogId === styledCatalog);
            if (seen.has(component.id)) throw Error('duplicate component ID in message');
            seen.add(component.id);
            this.components.set(component.id, clone(component));
          }
        } else {
          keys(body, ['surfaceId', 'path', 'value']);
          this.data = assign(this.data, body.path ?? '/', body.value);
        }
      }
      return this.snapshot();
    } catch (failure) {
      this.id = previous.id;
      this.catalogId = previous.catalogId;
      this.components = previous.components;
      this.data = previous.data;
      this.actions = previous.actions;
      throw failure;
    }
  }
  event(renderId: string) {
    const source = this.actions.get(renderId);
    if (!source) throw Error('unknown or disabled A2UI action');
    const component = this.components.get(source.componentId)!;
    const binding = component.action.event;
    const scope = at(this.data, source.scopePath || '/');
    return {
      name: binding.name,
      surfaceId: this.id,
      sourceComponentId: renderId,
      context: this.resolveContext(binding.context ?? {}, scope),
    };
  }
  private resolve(binding: any, scope: any): any {
    if (!object(binding)) return binding;
    const path = required(binding, 'path');
    return at(path.startsWith('/') ? this.data : scope, path.startsWith('/') ? path : '/' + path);
  }
  private resolveContext(value: any, scope: any): any {
    if (object(value) && typeof value.path === 'string') return this.resolve(value, scope) ?? null;
    if (Array.isArray(value)) return value.map((item) => this.resolveContext(item, scope));
    if (object(value))
      return Object.fromEntries(Object.entries(value).map(([key, item]) => [key, this.resolveContext(item, scope)]));
    return value;
  }
  private bindingPath(binding: any, scopePath: string) {
    const path = required(binding, 'path');
    return path === '/' ? '' : path === '.' ? scopePath : path.startsWith('/') ? path : scopePath + '/' + path;
  }
  private text(binding: any, scope: any, scopePath: string, fallback: string, missing: Set<string>) {
    if (!object(binding)) {
      const value = String(binding ?? '');
      return value.startsWith('${') ? '$' + value : value;
    }
    const path = this.bindingPath(binding, scopePath),
      value = this.resolve(binding, scope);
    if (value === undefined) missing.add('data:' + path);
    if (value === undefined || value === null || typeof value === 'string') {
      if (!path) throw Error('root object cannot be bound as string');
      const access = pointer(path)
        .map((segment) =>
          /^\d+$/.test(segment) && String(Number(segment)) === segment
            ? `[${segment}]`
            : `[${JSON.stringify(segment)}]`,
        )
        .join('');
      return '${data' + access + ' ?? ' + JSON.stringify(fallback) + '}';
    }
    const result = typeof value === 'object' ? JSON.stringify(value) : String(value);
    return result.startsWith('${') ? '$' + result : result;
  }
  private snapshot() {
    if (!this.components.has('root')) return { ready: false };
    const rendered = new Set<string>(),
      missing = new Set<string>(),
      actions = new Map<string, { componentId: string; scopePath: string }>();
    const build = (
      id: string,
      depth: number,
      stack: Set<string>,
      scope: any = this.data,
      scopePath = '',
      prefix = '',
    ): RecordValue => {
      if (depth > 32 || rendered.size >= 1000 || stack.has(id)) throw Error('cyclic or oversized component tree');
      const source = this.components.get(id);
      if (!source) {
        missing.add(id);
        throw Error('missing component: ' + id);
      }
      const renderId = prefix + id;
      if (rendered.has(renderId)) throw Error('duplicate rendered component: ' + renderId);
      rendered.add(renderId);
      const nextStack = new Set(stack);
      nextStack.add(id);
      let type = source.component;
      const node: RecordValue = { id: renderId, type };
      const props: RecordValue = {},
        style: RecordValue = {};
      // Match the native Basic Catalog presentation policy. The general document
      // runtime keeps its own default and explicit overflow semantics.
      if (['Column', 'Row', 'Card'].includes(type)) style.overflow = 'visible';
      const children: RecordValue[] = [];
      const append = (childId: string, childScope = scope, childPath = scopePath, childPrefix = prefix) => {
        if (!this.components.has(childId)) {
          missing.add(childId);
          return;
        }
        children.push(build(childId, depth + 1, nextStack, childScope, childPath, childPrefix));
      };
      if (['Column', 'Row', 'List'].includes(type)) {
        if (Array.isArray(source.children)) for (const child of source.children) append(child);
        else {
          const binding = source.children,
            path = this.bindingPath(binding, scopePath),
            items = this.resolve(binding, scope);
          if (items === undefined) missing.add('data:' + path);
          else if (!Array.isArray(items)) throw Error('dynamic children path must resolve to array');
          else
            items.forEach((item, index) =>
              append(binding.componentId, item, path + '/' + index, `__a2ui_${renderId}_${index}_`),
            );
        }
        if (type === 'List') {
          const horizontal = source.direction === 'horizontal';
          const contentId = '__a2ui_scroll_content_' + renderId;
          rendered.add(contentId);
          const content: RecordValue = {
            id: contentId,
            type: horizontal ? 'Row' : 'Column',
            style: { overflow: 'visible', gap: 10, padding: depth === 0 ? 18 : 8 },
            ...(children.length ? { children: [...children] } : {}),
          };
          children.splice(0, children.length, content);
          type = 'Scroll';
          props.orientation = horizontal ? 'horizontal' : 'vertical';
          Object.assign(style, { overflow: 'hidden', minWidth: 0, minHeight: 0, flexShrink: 1 });
          if (!horizontal) style.maxHeight = 420;
        } else {
          style.gap = 10;
          style.padding = depth === 0 ? 18 : 0;
        }
      } else if (type === 'Card') append(source.child);
      else if (type === 'Text') {
        props.text = this.text(source.text, scope, scopePath, '…', missing);
        style.fontSize = id === 'title' ? 22 : 15;
      } else if (type === 'Image') {
        props.url = this.text(source.url, scope, scopePath, '', missing);
        if (source.description !== undefined)
          props.description = this.text(source.description, scope, scopePath, '', missing);
        if (source.fit !== undefined) props.fit = source.fit;
        style.aspectRatio = 1.5;
      } else if (type === 'Button') {
        const label = this.components.get(source.child);
        if (!label) throw Error('Button child not yet available');
        if (label.component !== 'Text') throw Error('demo Button child must be Text');
        props.text = this.text(label.text, scope, scopePath, '…', missing);
        const context = source.action.event.context;
        if (context && !this.bindingsReady(context, scope)) {
          props.disabled = true;
          missing.add('event:' + renderId);
        } else actions.set(renderId, { componentId: id, scopePath });
      }
      if (source.backgroundColor !== undefined) style.backgroundColor = source.backgroundColor;
      if (source.color !== undefined) style.color = source.color;
      if (source.weight !== undefined) style.flexGrow = source.weight;
      node.type = type;
      if (Object.keys(props).length) node.props = props;
      if (Object.keys(style).length) node.style = style;
      if (children.length) node.children = children;
      return node;
    };
    const root = build('root', 0, new Set());
    this.actions = actions;
    return {
      ready: true,
      pending: missing.size > 0,
      ...(missing.size ? { missing: [...missing].sort() } : {}),
      templateInput: { template: { root }, data: clone(this.data) },
    };
  }
  private bindingsReady(value: any, scope: any): boolean {
    if (object(value) && typeof value.path === 'string') return this.resolve(value, scope) !== undefined;
    if (Array.isArray(value)) return value.every((item) => this.bindingsReady(item, scope));
    if (object(value)) return Object.values(value).every((item) => this.bindingsReady(item, scope));
    return true;
  }
}
