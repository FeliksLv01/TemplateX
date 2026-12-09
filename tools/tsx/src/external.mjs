import { existsSync, readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { parseSync } from 'oxc-parser';
import { catalog } from './catalog.mjs';

const VALID_NAME = /^[A-Za-z_]\w{0,63}$/;

const SCALAR_TYPES = {
  TSStringKeyword: 'string',
  TSNumberKeyword: 'number',
  TSBooleanKeyword: 'boolean',
  TSObjectKeyword: 'object',
  TSTypeLiteral: 'object',
  TSInterfaceDeclaration: 'object',
  TSArrayType: 'array',
  TSTupleType: 'array',
};

function resolveDeclarationPath(specifier, importerFile) {
  const base = resolve(dirname(importerFile), specifier);
  const candidates = [base + '.d.ts', base, base + '/index.d.ts'];
  for (const candidate of candidates) {
    if (existsSync(candidate)) return candidate;
  }
  return null;
}

function resolvePropType(node, localTypes, seen = new Set()) {
  if (!node) return null;
  if (node.type === 'TSParenthesizedType') return resolvePropType(node.typeAnnotation, localTypes, seen);

  if (node.type === 'TSUnionType') {
    const members = node.types.filter(
      (member) => member.type !== 'TSUndefinedKeyword' && member.type !== 'TSNullKeyword',
    );
    if (members.length === 1) return resolvePropType(members[0], localTypes, seen);
    if (members.length > 0 && members.every((member) => member.type === 'TSLiteralType')) {
      const literalKind = typeof members[0].literal?.value;
      if (literalKind === 'string' && members.every((m) => typeof m.literal?.value === 'string')) return 'string';
      if (literalKind === 'number' && members.every((m) => typeof m.literal?.value === 'number')) return 'number';
    }
    return null;
  }

  if (node.type === 'TSLiteralType') {
    const literalKind = typeof node.literal?.value;
    if (literalKind === 'string' || literalKind === 'number' || literalKind === 'boolean') return literalKind;
    return null;
  }

  if (node.type === 'TSTypeReference') {
    const typeName = node.typeName?.name;
    if (typeName === 'Record') return 'object';
    if (typeName === 'Array' || typeName === 'ReadonlyArray') return 'array';
    if (typeName && localTypes.has(typeName) && !seen.has(typeName)) {
      const target = localTypes.get(typeName);
      return resolvePropType(target.typeAnnotation ?? target, localTypes, new Set([...seen, typeName]));
    }
    return null;
  }

  return SCALAR_TYPES[node.type] ?? null;
}

function parseComponentFunction(fn, localTypes, fail) {
  const name = fn.id?.name;
  if (!name || !VALID_NAME.test(name) || catalog.has(name) || name === 'Component') {
    fail(fn, 'Invalid external component name: ' + name);
  }

  const props = Object.create(null);
  const events = Object.create(null);
  const manifestEvents = [];
  let children = false;

  const param = fn.params?.[0];
  if (param) {
    let typeNode = param.typeAnnotation?.typeAnnotation;
    if (typeNode?.type === 'TSTypeReference' && localTypes.has(typeNode.typeName?.name)) {
      const target = localTypes.get(typeNode.typeName.name);
      typeNode = target.typeAnnotation ?? target;
    }
    const members = typeNode?.members ?? typeNode?.body?.body;
    if (!members) fail(param, 'Expected an object props type for external component ' + name);

    for (const member of members) {
      const key = member.key?.name ?? member.key?.value;
      if (member.type !== 'TSPropertySignature' || member.computed || !key) continue;
      if (key === 'id' || key === 'style') continue;

      if (key === 'children') {
        children = true;
        continue;
      }

      if (/^on[A-Z]/.test(key)) {
        const rawEvent = key.slice(2).replace(/Capture$/, '');
        const eventName = rawEvent[0].toLowerCase() + rawEvent.slice(1);
        events[key] = true;
        if (!['press', 'longPress'].includes(eventName) && !manifestEvents.includes(eventName)) {
          manifestEvents.push(eventName);
        }
        continue;
      }

      const propType = resolvePropType(member.typeAnnotation?.typeAnnotation, localTypes);
      if (!propType) fail(member, `Unsupported prop type for ${name}.${key}`);
      props[key] = propType;
    }
  }

  const manifest = { name, props };
  if (children) manifest.children = true;
  if (manifestEvents.length) manifest.events = manifestEvents;

  return {
    name,
    props,
    events,
    children,
    style: catalog.get('View').style,
    manifest,
  };
}

export function loadExternalModule(specifier, importerFile, fail, importNode) {
  const filePath = resolveDeclarationPath(specifier, importerFile);
  if (!filePath) fail(importNode, 'Cannot resolve external component declaration ' + specifier);

  const source = readFileSync(filePath, 'utf8');
  const parsed = parseSync(filePath, source, { lang: 'ts' });
  if (parsed.errors.length) {
    fail(importNode, `Invalid declaration file ${filePath}: ${parsed.errors[0].message}`);
  }

  const localTypes = new Map();
  for (const stmt of parsed.program.body) {
    const decl = stmt.declaration ?? stmt;
    if (decl.type === 'TSInterfaceDeclaration' || decl.type === 'TSTypeAliasDeclaration') {
      localTypes.set(decl.id.name, decl);
    }
  }

  const exported = new Map();
  for (const stmt of parsed.program.body) {
    if (stmt.type !== 'ExportNamedDeclaration' || !stmt.declaration) continue;
    const decl = stmt.declaration;
    if (decl.type === 'TSDeclareFunction' || (decl.type === 'FunctionDeclaration' && decl.declare)) {
      const entry = parseComponentFunction(decl, localTypes, fail);
      exported.set(entry.name, entry);
    }
  }

  return { filePath, exported };
}
