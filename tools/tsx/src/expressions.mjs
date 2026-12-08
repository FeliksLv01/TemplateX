// Only Binding instances represent executable expressions. Strings stay literal until serialization.
export class Binding {
  constructor(code) {
    this.code = code;
  }
}
export function object(value) {
  return value !== null && typeof value === 'object' && !(value instanceof Binding) && !Array.isArray(value);
}
function code(value) {
  if (value instanceof Binding) return value.code;
  if (Array.isArray(value)) return '[' + value.map(code).join(', ') + ']';
  if (object(value))
    return (
      '{' +
      Object.entries(value)
        .map(([k, v]) => JSON.stringify(k) + ': ' + code(v))
        .join(', ') +
      '}'
    );
  return JSON.stringify(value);
}
export function serialize(value) {
  if (value instanceof Binding) return '${' + value.code + '}';
  if (Array.isArray(value)) return value.map(serialize);
  if (object(value)) return Object.fromEntries(Object.entries(value).map(([k, v]) => [k, serialize(v)]));
  if (typeof value === 'string' && value.startsWith('${')) return '$' + value;
  return value;
}
export function unwrap(n) {
  while (['ParenthesizedExpression', 'TSAsExpression', 'TSSatisfiesExpression', 'ChainExpression'].includes(n?.type))
    n = n.expression;
  return n;
}
export function condition(test, yes, no) {
  return test instanceof Binding
    ? new Binding('(' + code(test) + ' ? ' + code(yes) + ' : ' + code(no) + ')')
    : test
      ? yes
      : no;
}
const binary = new Map(
  Object.entries({
    '+': (a, b) => a + b,
    '-': (a, b) => a - b,
    '*': (a, b) => a * b,
    '/': (a, b) => a / b,
    '%': (a, b) => a % b,
    '<': (a, b) => a < b,
    '<=': (a, b) => a <= b,
    '>': (a, b) => a > b,
    '>=': (a, b) => a >= b,
    '==': (a, b) => a === b,
    '!=': (a, b) => a !== b,
    '&&': (a, b) => a && b,
    '||': (a, b) => a || b,
    '??': (a, b) => a ?? b,
  }),
);
export const builtins = new Map(
  Object.entries({
    len: (v) => (typeof v === 'string' ? [...v].length : Object.keys(v).length),
    concat: (...args) => args.join(''),
    min: Math.min,
    max: Math.max,
    abs: Math.abs,
  }),
);
export function keyOf(property, fail) {
  if (property.type !== 'Property' || property.computed || property.method || property.kind !== 'init')
    fail(property, 'Expected a named object property');
  const key = property.key.name ?? property.key.value;
  if (typeof key !== 'string') fail(property, 'Expected a string key');
  return key;
}
export function evaluate(node, scope, fail, interpolation) {
  const n = unwrap(node);
  const expr = (child) => evaluate(child, scope, fail, interpolation);
  const call = (name, args) => {
    if (!args.length || (['abs', 'len'].includes(name) && args.length !== 1)) fail(n, 'Invalid arity for ' + name);
    for (const arg of args) {
      if (arg instanceof Binding) continue;
      if (
        name === 'len'
          ? !(typeof arg === 'string' || object(arg) || Array.isArray(arg))
          : typeof arg !== (name === 'concat' ? 'string' : 'number')
      )
        fail(n, 'Invalid argument to ' + name);
    }
    return args.some((v) => v instanceof Binding)
      ? new Binding(name + '(' + args.map(code).join(', ') + ')')
      : builtins.get(name)(...args);
  };
  const finite = (v) => {
    if (typeof v === 'number' && (!Number.isFinite(v) || Math.abs(v) > Number.MAX_SAFE_INTEGER))
      fail(n, 'Unsafe numeric value');
    return v;
  };
  switch (n?.type) {
    case 'Literal':
      if (n.regex || n.bigint) fail(n, 'Expected a JSON literal');
      return finite(n.value);
    case 'Identifier':
      if (!scope.has(n.name)) fail(n, 'Unknown binding ' + n.name);
      return scope.get(n.name);
    case 'ArrayExpression':
      return n.elements.map((el) => (el ? expr(el) : fail(n, 'Sparse arrays are unsupported')));
    case 'ObjectExpression': {
      const result = Object.create(null);
      for (const p of n.properties) {
        if (p.type === 'SpreadElement') {
          const value = expr(p.argument);
          if (!object(value)) fail(p, 'Spread requires a known object shape');
          Object.assign(result, value);
        } else result[keyOf(p, fail)] = expr(p.value);
      }
      return result;
    }
    case 'MemberExpression': {
      const base = expr(n.object);
      const key = n.computed ? expr(n.property) : n.property.name;
      if (key === 'length' && !n.computed) {
        if (n.optional && base === null) return null;
        const length = call('len', [base]);
        return n.optional && base instanceof Binding
          ? condition(new Binding('(' + code(base) + ' ?? null) == null'), null, length)
          : length;
      }
      if (!(base instanceof Binding) && !(key instanceof Binding)) {
        if (base === null && n.optional) return null;
        if (base == null || !Object.hasOwn(base, key)) fail(n, 'Missing constant property ' + key);
        return base[key];
      }
      const dot = !n.computed && /^[a-zA-Z_]\w*$/.test(key);
      return new Binding(code(base) + (n.optional ? '?.' : dot ? '.' : '') + (dot ? key : '[' + code(key) + ']'));
    }
    case 'BinaryExpression':
    case 'LogicalExpression': {
      const op = { '===': '==', '!==': '!=' }[n.operator] ?? n.operator;
      if (!binary.has(op)) fail(n, 'Unsupported operator ' + n.operator);
      const left = expr(n.left),
        right = expr(n.right);
      if (!(left instanceof Binding || right instanceof Binding)) return finite(binary.get(op)(left, right));
      return new Binding('(' + code(left) + ' ' + op + ' ' + code(right) + ')');
    }
    case 'UnaryExpression': {
      if (!['!', '+', '-'].includes(n.operator)) fail(n, 'Unsupported operator ' + n.operator);
      const v = expr(n.argument);
      if (v instanceof Binding) return new Binding('(' + n.operator + code(v) + ')');
      return finite(n.operator === '!' ? !v : n.operator === '-' ? -v : +v);
    }
    case 'ConditionalExpression':
      return condition(expr(n.test), expr(n.consequent), expr(n.alternate));
    case 'CallExpression': {
      const name = n.callee.name;
      if (n.optional || n.callee.type !== 'Identifier' || !builtins.has(name) || scope.has(name))
        fail(n, 'Unsupported call ' + (name ?? n.callee.type));
      return call(name, n.arguments.map(expr));
    }
    case 'TemplateLiteral': {
      const parts = [];
      for (const [i, quasi] of n.quasis.entries()) {
        if (quasi.value.cooked) parts.push(quasi.value.cooked);
        if (i < n.expressions.length) {
          const value = expr(n.expressions[i]);
          if (value instanceof Binding) {
            interpolation(n.expressions[i]);
            parts.push(value);
          } else if (object(value) || Array.isArray(value)) fail(n, 'Expected a scalar interpolation');
          else parts.push(String(value));
        }
      }
      return parts.length ? call('concat', parts) : '';
    }
    default:
      fail(n ?? node, 'Unsupported expression ' + (n?.type ?? ''));
  }
}
