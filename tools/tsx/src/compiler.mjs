import { parseSync } from 'oxc-parser';
import { catalog } from './catalog.mjs';
import { Binding, builtins, condition, evaluate, keyOf, object, serialize, unwrap } from './expressions.mjs';
import { loadExternalModule } from './external.mjs';

export function compile(
  source,
  file = 'template.tsx',
  { interpolation = () => {}, onExternalManifests = () => {} } = {},
) {
  const fail = (node, message) => {
    const lines = source.slice(0, node?.start ?? 0).split(/\r\n|[\r\n]/);
    throw Error(file + ':' + lines.length + ':' + (lines.at(-1).length + 1) + ': ' + message);
  };
  const parsed = parseSync(file, source, { lang: 'tsx' });
  if (parsed.errors.length) fail(parsed.errors[0].labels[0], parsed.errors[0].message);
  const globals = new Map(),
    functions = new Map(),
    types = new Map(),
    tags = new Map(),
    externals = new Map();
  const components = Object.create(null),
    reserved = new Set(),
    anonymous = [];
  const expr = (n, scope) => evaluate(n, scope, fail, interpolation);
  const validName = (s) => /^[A-Za-z_]\w{0,63}$/.test(s);
  let main;
  function constants(n, scope) {
    if (n.kind !== 'const' || n.declare) fail(n, 'Only initialized const declarations are supported');
    for (const d of n.declarations) {
      if (d.id.type !== 'Identifier' || !d.init) fail(d, 'Expected a named constant with an initializer');
      scope.set(d.id.name, expr(d.init, scope));
    }
  }
  for (const stmt of parsed.program.body) {
    const n = stmt.declaration ?? stmt;
    switch (n.type) {
      case 'EmptyStatement':
        break;
      case 'ImportDeclaration': {
        const importSource = n.source.value;
        if (!n.specifiers.length) fail(n, 'Expected named imports');

        if (importSource === 'templatex') {
          for (const s of n.specifiers) {
            if (s.type !== 'ImportSpecifier') fail(s, 'Expected a named import');
            const name = s.imported.name;
            if (catalog.has(name)) tags.set(s.local.name, name);
            else if (name === 'event' || name === 'set' || builtins.has(name)) {
              if (s.local.name !== name) fail(s, 'Use the original helper name ' + name);
            } else if (
              !['Props', 'Theme', 'ActionSpec', 'EventConfig', 'GestureConfig', 'BaseStyle', 'Element'].includes(name)
            ) {
              fail(s, 'Unknown templatex import ' + name);
            }
          }
          break;
        }

        if (importSource.startsWith('./') || importSource.startsWith('../')) {
          if (n.importKind === 'type') break;
          const { exported } = loadExternalModule(importSource, file, fail, n);
          for (const s of n.specifiers) {
            if (s.type !== 'ImportSpecifier') fail(s, 'Expected a named import for external component');
            if (s.importKind === 'type') continue;
            const importedName = s.imported.name;
            const entry = exported.get(importedName);
            if (!entry) fail(s, `Unknown external component ${importedName} in ${importSource}`);
            tags.set(s.local.name, importedName);
            externals.set(importedName, entry);
          }
          break;
        }

        fail(n, 'Only templatex or relative .d.ts component imports are supported');
      }
      case 'TSInterfaceDeclaration':
      case 'TSTypeAliasDeclaration':
        types.set(n.id.name, n);
        break;
      case 'VariableDeclaration':
        constants(n, globals);
        break;
      case 'FunctionDeclaration':
        if (n.async || n.generator || !n.body) fail(n, 'Expected a synchronous function component');
        if (stmt.type === 'ExportDefaultDeclaration') main = n;
        else {
          const name = n.id?.name;
          if (!name || !validName(name) || catalog.has(name) || name === 'Component') fail(n, 'Invalid component name');
          functions.set(name, n);
        }
        break;
      default:
        fail(n, 'Unsupported declaration ' + n.type);
    }
    if (stmt.type === 'ExportDefaultDeclaration' && n !== main) fail(stmt, 'Expected a default function component');
  }
  if (!main) fail(null, 'Missing default function component');

  function resolve(n, seen = new Set()) {
    if (n?.type !== 'TSTypeReference') return n;
    const name = n.typeName.name;
    if (['Array', 'ReadonlyArray', 'Record'].includes(name)) return n;
    if (!types.has(name) || seen.has(name)) fail(n, 'Unknown or recursive type ' + name);
    const decl = types.get(name);
    return resolve(decl.typeAnnotation ?? decl, new Set([...seen, name]));
  }
  function schema(param) {
    if (!param) return {};
    const n = resolve(param.typeAnnotation?.typeAnnotation);
    const members = n?.members ?? n?.body?.body;
    if (!members || n.extends?.length) fail(param, 'Expected an explicit object props type');
    const fields = Object.create(null);
    for (const m of members) {
      const key = m.key?.name ?? m.key?.value;
      if (m.type !== 'TSPropertySignature' || m.computed || !validName(key ?? '') || m.optional)
        fail(m, 'Expected a required named component prop');
      const t = resolve(m.typeAnnotation?.typeAnnotation);
      const kinds = {
        TSStringKeyword: 'string',
        TSNumberKeyword: 'number',
        TSBooleanKeyword: 'boolean',
        TSObjectKeyword: 'object',
        TSTypeLiteral: 'object',
        TSInterfaceDeclaration: 'object',
        TSArrayType: 'array',
        TSTupleType: 'array',
      };
      fields[key] =
        t?.type === 'TSTypeReference' ? (t.typeName.name === 'Record' ? 'object' : 'array') : kinds[t?.type];
      if (!fields[key]) fail(m, 'Unsupported component prop type');
    }
    return fields;
  }
  for (const [name, fn] of functions) components[name] = { props: schema(fn.params[0]) };

  function render(fn, scope, cell = false) {
    fn = unwrap(fn);
    if (fn?.type !== 'ArrowFunctionExpression' || fn.async || fn.params.length > 2)
      fail(fn, 'Expected a synchronous (item, index) => JSX renderer');
    const local = new Map(scope);
    for (const [i, p] of fn.params.entries()) {
      if (p.type !== 'Identifier') fail(p, 'Expected a named renderer parameter');
      local.set(p.name, new Binding(i === 0 ? 'item' : 'index'));
    }
    return element(fn.body, local, cell);
  }
  function listener(n, scope, gesture) {
    const local = new Map(scope).set('event', new Binding('event'));
    n = unwrap(n);
    let config;
    if (n?.type === 'CallExpression' && n.callee.name === 'set' && !n.optional && !scope.has('set')) {
      if (n.arguments.length !== 1) fail(n, 'set requires one patch');
      config = { action: 'set', params: expr(n.arguments[0], local) };
    } else config = expr(n, local);
    if (!object(config)) fail(n, 'Expected an event configuration');
    const allowed = ['action', 'params', 'actions', ...(gesture ? ['stopPropagation'] : [])];
    if (
      Object.keys(config).some((k) => !allowed.includes(k)) ||
      ('stopPropagation' in config && typeof config.stopPropagation !== 'boolean')
    )
      fail(n, 'Invalid event fields');
    const patch = (p) => object(p) || p instanceof Binding;
    if ('actions' in config) {
      if ('action' in config || 'params' in config || !Array.isArray(config.actions))
        fail(n, 'Expected a separate actions array');
      for (const step of config.actions) {
        if (
          !object(step) ||
          typeof step.type !== 'string' ||
          !step.type ||
          Object.keys(step).some((k) => !['type', 'params', 'when'].includes(k)) ||
          ('params' in step && !patch(step.params)) ||
          ('when' in step && typeof step.when !== 'boolean' && !(step.when instanceof Binding))
        )
          fail(n, 'Invalid action step');
      }
    } else if (config.action !== 'set' || !patch(config.params)) fail(n, 'Expected a set action with patch params');
    return config;
  }
  function element(node, scope, cell = false) {
    const n = unwrap(node);
    if (n?.type !== 'JSXElement') fail(n, 'Expected one JSX element');
    const opening = n.openingElement,
      tag = opening.name.name;
    const name = tags.get(tag) ?? tag;
    const composite = Object.hasOwn(components, name);
    const entry = catalog.get(name) ?? externals.get(name);
    if (!entry && !composite) fail(opening, 'Unknown component ' + tag);
    const result = composite ? { type: 'Component', component: name } : { type: name };
    const attributes = new Set();
    for (const attr of opening.attributes) {
      if (attr.type !== 'JSXAttribute' || attr.name.type !== 'JSXIdentifier')
        fail(attr, 'Expected a named JSX attribute');
      const key = attr.name.name;
      if (attributes.has(key)) fail(attr, 'Duplicate attribute ' + key);
      attributes.add(key);
      const v = attr.value?.expression ?? attr.value;
      const value = () => (v ? expr(v, scope) : true);
      if (key === 'id') {
        result.id = value();
        if (typeof result.id !== 'string' || !result.id || result.id.includes('/'))
          fail(attr, 'Expected a static nonempty id');
        reserved.add(result.id);
      } else if (key === 'style') {
        result.style = value();
        if (!object(result.style)) fail(attr, 'Expected a style object');
        for (const k of Object.keys(result.style)) {
          if (!Object.hasOwn((entry ?? catalog.get('View')).style, k)) fail(attr, 'Unsupported style ' + k);
        }
      } else if (name === 'List' && key === 'cells') {
        if (unwrap(v)?.type !== 'ObjectExpression') fail(attr, 'Expected a cells object');
        result.cells = Object.create(null);
        for (const p of unwrap(v).properties) {
          const cell = keyOf(p, fail);
          const rendered = render(p.value, scope, true);
          if (rendered.type !== 'Component' || rendered.style || rendered.id)
            fail(p, 'A cell must call a component with props only');
          result.cells[cell] = { component: rendered.component, props: rendered.props ?? {} };
        }
        if (!Object.keys(result.cells).length) fail(attr, 'Expected at least one cell');
      } else if (entry && Object.hasOwn(entry.events, key)) {
        const event = key.slice(2).replace(/Capture$/, '');
        const eventName = event[0].toLowerCase() + event.slice(1);
        const handlers = ((result.events ??= {})[eventName] ??= {});
        const config = listener(v ?? attr, scope, ['Press', 'LongPress'].includes(event));
        if (key.endsWith('Capture')) handlers.capture = config;
        else Object.assign(handlers, config);
      } else {
        if (!Object.hasOwn(composite ? components[name].props : entry.props, key))
          fail(attr, 'Unsupported ' + name + ' property ' + key);
        (result.props ??= Object.create(null))[key] = value();
      }
    }
    if (composite && Object.keys(components[name].props).some((k) => !attributes.has(k)))
      fail(opening, 'Missing component prop for ' + name);
    if (!result.id && !cell) anonymous.push(result);
    for (const child of n.children) {
      if ((child.type === 'JSXText' && !child.value.trim()) || child.expression?.type === 'JSXEmptyExpression')
        continue;
      const body = unwrap(child.expression ?? child);
      if (name === 'List') {
        if (result.template || result.cells) fail(child, 'List requires exactly one renderer or cells');
        result.template = render(body, scope);
      } else {
        if (!entry?.children) fail(child, name + ' does not accept children');
        let rendered;
        if (body.type === 'LogicalExpression' && body.operator === '&&') {
          const test = expr(body.left, scope);
          rendered = element(body.right, scope);
          rendered.style = { ...rendered.style, display: condition(test, rendered.style?.display ?? 'flex', 'none') };
        } else rendered = element(body, scope);
        (result.children ??= []).push(rendered);
      }
    }
    if (name === 'List' && (!attributes.has('items') || !(result.cells || result.template)))
      fail(n, 'List requires items and a renderer');
    if (['Scroll', 'Card'].includes(name) && result.children?.length !== 1) fail(n, name + ' requires one child');
    if (['Text', 'Button'].includes(name) && !attributes.has('text')) fail(n, name + ' requires text');
    if (name === 'RichText' && !attributes.has('spans')) fail(n, 'RichText requires spans');
    if (
      name === 'Image' &&
      (attributes.has('url') === attributes.has('src') || (attributes.has('fit') && attributes.has('mode')))
    )
      fail(n, 'Image requires exactly one source and at most one fit mode');
    if (name === 'Divider' && attributes.has('axis') && attributes.has('orientation'))
      fail(n, 'Duplicate divider axis');
    return result;
  }
  function body(fn, root) {
    const scope = new Map(globals),
      param = fn.params[0];
    if (fn.params.length > 1) fail(fn, 'Expected at most one props parameter');
    if (param?.type === 'ObjectPattern') {
      for (const p of param.properties) {
        const key = keyOf(p, fail);
        if (p.value.type !== 'Identifier' || (root && !['data', 'theme'].includes(key)))
          fail(p, 'Unsupported parameter binding');
        scope.set(p.value.name, new Binding(root ? key : 'props.' + key));
      }
    } else if (param?.type === 'Identifier') {
      scope.set(param.name, root ? { data: new Binding('data'), theme: new Binding('theme') } : new Binding('props'));
    } else if (param) fail(param, 'Unsupported parameter binding');
    const statements = fn.body.body;
    for (const stmt of statements.slice(0, -1)) {
      if (stmt.type !== 'VariableDeclaration') fail(stmt, 'Unsupported statement ' + stmt.type);
      constants(stmt, scope);
    }
    const last = statements.at(-1);
    if (last?.type !== 'ReturnStatement') fail(last ?? fn, 'Expected a final JSX return');
    return element(last.argument, scope);
  }
  const template = { root: body(main, true) };
  for (const [name, fn] of functions) components[name].root = body(fn, false);
  if (functions.size) template.components = components;
  let nextId = 0;
  for (const node of anonymous) {
    while (reserved.has('n' + nextId)) nextId++;
    node.id = 'n' + nextId++;
  }
  if (externals.size) {
    onExternalManifests([...externals.values()].map((entry) => entry.manifest));
  }
  return { template: serialize(template), data: {} };
}
