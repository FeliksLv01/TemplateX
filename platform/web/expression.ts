import { CharStream, CommonTokenStream } from 'antlr4';
import TemplateXExpressionLexer from './generated_expression/TemplateXExpressionLexer';
import TemplateXExpressionParser from './generated_expression/TemplateXExpressionParser';

export type JSONValue = null | boolean | number | string | JSONValue[] | { [key: string]: JSONValue };
type Kind =
  | 'literal'
  | 'identifier'
  | 'access'
  | 'chain'
  | 'call'
  | 'array'
  | 'object'
  | 'unary'
  | 'binary'
  | 'conditional';
type Ast = {
  kind: Kind;
  name?: string;
  literal?: JSONValue;
  children: Ast[];
  keys?: string[];
  optional?: boolean;
  line: number;
  column: number;
};
type Read = { value: JSONValue; missing: boolean; path?: string; short?: boolean };
const missing = Symbol('missing');
type RuntimeValue = JSONValue | typeof missing;
const encoder = new TextEncoder();
const pointer = (value: string) => value.replaceAll('~', '~0').replaceAll('/', '~1');
const rules = (context: any, index: number): any[] =>
  (context?.children ?? []).filter((child: any) => child.ruleIndex === index);
const isObject = (value: unknown): value is Record<string, JSONValue> =>
  value !== null && typeof value === 'object' && !Array.isArray(value);
const kindOf = (value: unknown) =>
  value === null ? 'null' : Array.isArray(value) ? 'array' : typeof value === 'object' ? 'object' : typeof value;
function fail(message: string, line = 1, column = 0): never {
  throw new Error(`${message} at ${line}:${column}`);
}
function numberPolicy(value: number) {
  if (!Number.isFinite(value)) fail('ArithmeticError: non-finite number');
  if (Number.isInteger(value) && !Number.isSafeInteger(value)) fail('ArithmeticError: unsafe integer');
}
function scalarCount(value: string) {
  let n = 0;
  for (const scalar of value) {
    const cp = scalar.codePointAt(0)!;
    if (cp >= 0xd800 && cp <= 0xdfff) fail('UnicodeError: invalid scalar');
    n++;
  }
  return n;
}
function decodeString(source: string) {
  if (source[0] === '"') {
    const value = JSON.parse(source) as string;
    scalarCount(value);
    return value;
  }
  let result = '';
  for (let i = 1; i < source.length - 1; i++) {
    const c = source[i];
    if (c !== '\\') {
      result += c;
      continue;
    }
    const next = source[++i];
    const escapes: Record<string, string> = {
      n: '\n',
      r: '\r',
      t: '\t',
      b: '\b',
      f: '\f',
      '\\': '\\',
      '/': '/',
      '"': '"',
      "'": "'",
    };
    if (next === 'u') {
      const hex = source.slice(i + 1, i + 5);
      if (!/^[a-fA-F0-9]{4}$/.test(hex)) fail('UnicodeError: invalid escape');
      result += String.fromCharCode(parseInt(hex, 16));
      i += 4;
    } else if (Object.hasOwn(escapes, next)) result += escapes[next];
    else fail('UnicodeError: invalid escape');
  }
  scalarCount(result);
  return result;
}
function build(tree: any, budget: { nodes: number }, depth = 0): Ast {
  if (depth > 64) fail('BudgetError: AST depth');
  if (++budget.nodes > 512) fail('BudgetError: AST nodes');
  const c: any[] = tree.children ?? [],
    rule = tree.ruleIndex,
    line = tree.start?.line ?? 1,
    column = tree.start?.column ?? 0;
  const node = (kind: Kind, name?: string): Ast => ({ kind, name, children: [], line, column });
  const descend = (child: any) => build(child, budget, depth + 1);
  if (rule === TemplateXExpressionParser.RULE_primary) {
    if (tree.expression()) return descend(tree.expression());
    if (tree.Identifier()) {
      const n = node(c.length === 1 ? 'identifier' : 'call', tree.Identifier().getText());
      n.children = rules(tree.arguments(), TemplateXExpressionParser.RULE_expression).map(descend);
      if (n.kind === 'call') {
        if (!['len', 'concat', 'min', 'max', 'abs'].includes(n.name!)) fail(`UnknownFunction: ${n.name}`, line, column);
        if (n.name === 'len' || n.name === 'abs' ? n.children.length !== 1 : n.children.length === 0)
          fail(`ArityError: ${n.name}`, line, column);
      }
      return n;
    }
    const first = c[0].getText();
    if (first === '[' || first === '{') {
      const n = node(first === '[' ? 'array' : 'object');
      n.children = rules(tree.arguments(), TemplateXExpressionParser.RULE_expression).map(descend);
      if (tree.members()) {
        const seen = new Set<string>();
        n.keys = [];
        for (const member of rules(tree.members(), TemplateXExpressionParser.RULE_member)) {
          const key = decodeString(member.String().getText());
          if (seen.has(key)) fail(`DuplicateKey: ${key}`, line, column);
          seen.add(key);
          n.keys.push(key);
          n.children.push(descend(member.expression()));
        }
      }
      return n;
    }
    const n = node('literal');
    n.literal = tree.String()
      ? decodeString(first)
      : tree.Number()
        ? Number(first)
        : first === 'null'
          ? null
          : first === 'true';
    if (typeof n.literal === 'number') numberPolicy(n.literal);
    return n;
  }
  if (rule === TemplateXExpressionParser.RULE_postfix) {
    let base = descend(c[0]),
      optional = false;
    for (let i = 1; i < c.length; ) {
      const n = node('access');
      n.optional = c[i].getText() === '?.';
      optional ||= n.optional;
      n.children.push(base);
      if (n.optional) i++;
      if (c[i].getText() === '.' || (n.optional && c[i].getText() !== '[')) {
        n.children.push({ ...node('literal'), literal: c[i + (n.optional ? 0 : 1)].getText() });
        i += n.optional ? 1 : 2;
      } else {
        n.children.push(descend(c[i + 1]));
        i += 3;
      }
      base = n;
    }
    return optional ? { ...node('chain'), children: [base] } : base;
  }
  if (rule === TemplateXExpressionParser.RULE_unary && c.length === 2)
    return { ...node('unary', c[0].getText()), children: [descend(c[1])] };
  if (rule === TemplateXExpressionParser.RULE_conditional && c.length === 5)
    return { ...node('conditional'), children: [descend(c[0]), descend(c[2]), descend(c[4])] };
  let base = descend(c[0]);
  if (rule === TemplateXExpressionParser.RULE_parse) return base;
  for (let i = 1; i + 1 < c.length; i += 2)
    base = { ...node('binary', c[i].getText()), children: [base, descend(c[i + 1])] };
  return base;
}
function infer(node: Ast): string {
  const types = node.children.map(infer),
    require = (actual: string, expected: string) => {
      if (actual !== 'unknown' && actual !== expected) fail('TypeError: incompatible operand', node.line, node.column);
    };
  switch (node.kind) {
    case 'literal':
      return kindOf(node.literal);
    case 'identifier':
      return 'unknown';
    case 'array':
      return 'array';
    case 'object':
      return 'object';
    case 'access':
      if (node.optional && types[0] === 'null') return 'unknown';
      if (types[0] === 'object') require(types[1], 'string');
      else if (types[0] === 'array') require(types[1], 'number');
      else if (types[0] !== 'unknown') fail('TypeError: invalid member access', node.line, node.column);
      return 'unknown';
    case 'chain':
      return types[0];
    case 'unary':
      require(types[0], node.name === '!' ? 'boolean' : 'number');
      return node.name === '!' ? 'boolean' : 'number';
    case 'conditional':
      require(types[0], 'boolean');
      return types[1] === types[2] ? types[1] : 'unknown';
    case 'binary':
      if (node.name === '??') return types[0] === 'null' ? types[1] : 'unknown';
      if (node.name === '==' || node.name === '!=') return 'boolean';
      if (node.name === '&&' || node.name === '||') {
        require(types[0], 'boolean');
        require(types[1], 'boolean');
        return 'boolean';
      }
      require(types[0], 'number');
      require(types[1], 'number');
      return ['<', '<=', '>', '>='].includes(node.name!) ? 'boolean' : 'number';
    case 'call':
      if (node.name === 'len') {
        if (!['unknown', 'string', 'array', 'object'].includes(types[0]))
          fail('TypeError: invalid len argument', node.line, node.column);
      } else for (const type of types) require(type, node.name === 'concat' ? 'string' : 'number');
      return node.name === 'concat' ? 'string' : 'number';
  }
}
export interface ExpressionResult {
  value: JSONValue;
  reads: Set<string>;
  steps: number;
}
export type CompiledExpression = ((context: Record<string, JSONValue>) => ExpressionResult) & {
  /** Non-optional member chain with literal string keys; empty for computed expressions. */
  readonly staticMemberPath: readonly string[];
};
function staticMemberPath(ast: Ast): readonly string[] {
  const path: string[] = [];
  let member = ast;
  while (member.kind === 'access' && !member.optional) {
    const key = member.children[1];
    if (key.kind !== 'literal' || typeof key.literal !== 'string') return Object.freeze([]);
    path.push(key.literal);
    member = member.children[0];
  }
  if (member.kind !== 'identifier') return Object.freeze([]);
  path.push(member.name!);
  return Object.freeze(path.reverse());
}
export function compileExpression(source: string): CompiledExpression {
  if (encoder.encode(source).length > 8192) fail('BudgetError: source bytes');
  scalarCount(source);
  let syntaxError: Error | undefined;
  const listener = {
    syntaxError: (_recognizer: unknown, _symbol: unknown, line: number, column: number) => {
      syntaxError ??= new Error(`SyntaxError at ${line}:${column}`);
    },
  };
  const lexer = new TemplateXExpressionLexer(new CharStream(source));
  lexer.removeErrorListeners();
  lexer.addErrorListener(listener);
  const tokens = new CommonTokenStream(lexer);
  tokens.fill();
  if (tokens.tokens.length > 512) fail('BudgetError: tokens');
  let nesting = 0;
  for (const token of tokens.tokens) {
    const text = token.text;
    if (text === '(' || text === '[' || text === '{') {
      if (++nesting > 64) fail('BudgetError: parser nesting');
    } else if ((text === ')' || text === ']' || text === '}') && nesting) nesting--;
  }
  const parser = new TemplateXExpressionParser(tokens);
  parser.removeErrorListeners();
  parser.addErrorListener(listener);
  const tree = parser.parse();
  if (syntaxError) throw syntaxError;
  const ast = build(tree, { nodes: 0 });
  infer(ast);
  const checkDepth = (n: Ast, depth = 0): void => {
    if (depth > 64) fail('BudgetError: AST depth', n.line, n.column);
    n.children.forEach((child) => checkDepth(child, depth + 1));
  };
  checkDepth(ast);
  const evaluate = (context: Record<string, JSONValue>): ExpressionResult => {
    const reads = new Set<string>();
    let steps = 0,
      nodes = 0,
      bytes = 0;
    const scan = (value: JSONValue, depth = 0): void => {
      if (++nodes > 10000 || depth > 64) fail('BudgetError: value nodes/depth');
      if (typeof value === 'number') numberPolicy(value);
      if (typeof value === 'string') {
        bytes += encoder.encode(value).length;
        if (bytes > 65536) fail('BudgetError: string bytes');
        scalarCount(value);
      } else if (Array.isArray(value)) value.forEach((v) => scan(v, depth + 1));
      else if (isObject(value))
        for (const [k, v] of Object.entries(value)) {
          bytes += encoder.encode(k).length;
          if (bytes > 65536) fail('BudgetError: string bytes');
          scalarCount(k);
          scan(v, depth + 1);
        }
    };
    if (!isObject(context)) fail('TypeError: context must be object');
    scan(context);
    const present = (v: Read) => {
      if (v.missing) fail('MissingError: missing value');
      return v.value;
    };
    const num = (v: Read) => {
      const x = present(v);
      if (typeof x !== 'number') fail('TypeError: expected number');
      return x;
    };
    const bool = (v: Read) => {
      const x = present(v);
      if (typeof x !== 'boolean') fail('TypeError: expected bool');
      return x;
    };
    const equal = (a: JSONValue, b: JSONValue): boolean => {
      if (++steps > 10000) fail('BudgetError: comparison steps');
      if (kindOf(a) !== kindOf(b)) return false;
      if (Array.isArray(a) && Array.isArray(b)) return a.length === b.length && a.every((v, i) => equal(v, b[i]));
      if (isObject(a) && isObject(b)) {
        const ak = Object.keys(a).sort(),
          bk = Object.keys(b).sort();
        return ak.length === bk.length && ak.every((key, i) => key === bk[i] && equal(a[key], b[key]));
      }
      return a === b;
    };
    const run = (n: Ast, depth = 0): Read => {
      if (++steps > 10000 || depth > 64) fail('BudgetError: evaluation steps/depth', n.line, n.column);
      const child = (i: number) => run(n.children[i], depth + 1),
        value = (v: JSONValue): Read => ({ value: v, missing: false });
      let result: Read;
      switch (n.kind) {
        case 'literal':
          result = value(n.literal!);
          break;
        case 'identifier': {
          const path = '/' + pointer(n.name!);
          reads.add(path);
          result = { value: context[n.name!] ?? null, missing: !Object.hasOwn(context, n.name!), path };
          break;
        }
        case 'chain':
          result = { ...child(0), short: false };
          break;
        case 'access': {
          const base = child(0);
          if (base.short) {
            result = base;
            break;
          }
          if (n.optional && (base.missing || base.value === null)) {
            result = { ...base, value: null, missing: true, short: true };
            break;
          }
          const key = child(1);
          const target = present(base),
            k = present(key);
          let found = false,
            v: JSONValue = null,
            segment = '';
          if (isObject(target)) {
            if (typeof k !== 'string') fail('TypeError: object key must be string');
            segment = k;
            found = Object.hasOwn(target, k);
            if (found) v = target[k];
          } else if (Array.isArray(target)) {
            const index = num(key);
            if (!Number.isInteger(index)) fail('TypeError: array index must be integer');
            segment = String(index);
            found = index >= 0 && index < target.length;
            if (found) v = target[index];
          } else fail('TypeError: member access needs object or array');
          const path = base.path ? base.path + '/' + pointer(segment) : undefined;
          if (path) reads.add(path);
          result = { value: v, missing: !found, path };
          break;
        }
        case 'array':
        case 'object': {
          const values = n.children.map((_, i) => present(child(i)));
          result = value(n.kind === 'array' ? values : Object.fromEntries(values.map((v, i) => [n.keys![i], v])));
          break;
        }
        case 'conditional':
          result = child(bool(child(0)) ? 1 : 2);
          break;
        case 'unary': {
          const v = child(0);
          result = value(n.name === '!' ? !bool(v) : n.name === '-' ? -num(v) : num(v));
          break;
        }
        case 'binary': {
          const a = child(0),
            op = n.name!;
          if (op === '??') {
            result = a.missing || a.value === null ? child(1) : a;
            break;
          }
          if (op === '&&') {
            result = value(bool(a) && bool(child(1)));
            break;
          }
          if (op === '||') {
            result = value(bool(a) || bool(child(1)));
            break;
          }
          const b = child(1);
          present(a);
          present(b);
          if (op === '==' || op === '!=') {
            result = value(equal(a.value, b.value) === (op === '=='));
            break;
          }
          const x = num(a),
            y = num(b);
          if (op === '<') {
            result = value(x < y);
            break;
          }
          if (op === '<=') {
            result = value(x <= y);
            break;
          }
          if (op === '>') {
            result = value(x > y);
            break;
          }
          if (op === '>=') {
            result = value(x >= y);
            break;
          }
          if ((op === '/' || op === '%') && y === 0) fail('ArithmeticError: division by zero');
          const v = op === '+' ? x + y : op === '-' ? x - y : op === '*' ? x * y : op === '/' ? x / y : x % y;
          numberPolicy(v);
          result = value(v);
          break;
        }
        case 'call': {
          const args = n.children.map((_, i) => present(child(i)));
          if (n.name === 'len') {
            const x = args[0];
            if (typeof x === 'string') result = value(scalarCount(x));
            else if (Array.isArray(x)) result = value(x.length);
            else if (isObject(x)) result = value(Object.keys(x).length);
            else fail('TypeError: len expects string, array or object');
            break;
          }
          if (n.name === 'concat') {
            if (args.some((x) => typeof x !== 'string')) fail('TypeError: concat expects strings');
            const text = args.join('');
            if (encoder.encode(text).length > 65536) fail('BudgetError: concat size');
            result = value(text);
            break;
          }
          if (args.some((x) => typeof x !== 'number')) fail('TypeError: expected number');
          const numbers = args as number[];
          result = value(
            n.name === 'abs' ? Math.abs(numbers[0]) : n.name === 'min' ? Math.min(...numbers) : Math.max(...numbers),
          );
          break;
        }
      }
      scan(result.value);
      return result;
    };
    const result = run(ast);
    present(result);
    return { value: result.value, reads, steps };
  };
  return Object.defineProperty(evaluate, 'staticMemberPath', { value: staticMemberPath(ast) }) as CompiledExpression;
}
