import {
  applyGeneratedNodeProperty,
  createGeneratedNodeProperties,
  type GeneratedNodeProperties,
} from './generated_node_properties';

export type PropertyValue = null | boolean | number | string | PropertyValue[] | { [key: string]: PropertyValue };
export type Mutation =
  | { op: 'create'; id: string; type: string }
  | { op: 'property'; id: string; domain: 'props' | 'style'; name: string; remove: boolean; value?: PropertyValue }
  | { op: 'event'; id: string; handle: string }
  | { op: 'insert'; parent: string; child: string; index: number }
  | { op: 'remove'; parent: string; child: string }
  | { op: 'delete' | 'root'; id: string };
export interface NodeData {
  id: string;
  type: string;
  props: Readonly<Record<string, PropertyValue>>;
  style: Readonly<Record<string, PropertyValue>>;
  typed: Readonly<GeneratedNodeProperties>;
  event: string;
  parent: string | null;
  children: readonly string[];
}
export class StoredNode {
  private listeners = new Set<() => void>();
  constructor(public value: NodeData) {}
  subscribe = (listener: () => void) => {
    this.listeners.add(listener);
    return () => {
      this.listeners.delete(listener);
    };
  };
  snapshot = () => this.value;
  notify() {
    for (const listener of this.listeners) listener();
  }
}
export class NodeStore {
  private nodes = new Map<string, StoredNode>();
  private root = '';
  private structure: readonly StoredNode[] = [];
  private listeners = new Set<() => void>();
  get(id: string) {
    return this.nodes.get(id);
  }
  get rootId() {
    return this.root;
  }
  get size() {
    return this.nodes.size;
  }
  subscribe = (listener: () => void) => {
    this.listeners.add(listener);
    return () => {
      this.listeners.delete(listener);
    };
  };
  snapshot = () => this.structure;

  apply(operations: readonly Mutation[]) {
    if (!operations.length) return;
    // Validate before publication. Copy the index, but only replace touched data.
    const next = new Map(this.nodes),
      changed = new Map<StoredNode, NodeData>();
    let root = this.root,
      structural = false;
    const node = (id: string) => {
      const value = next.get(id);
      if (!value) throw new Error(`Missing node: ${id}`);
      return value;
    };
    const data = (id: string) => {
      const item = node(id);
      return changed.get(item) ?? item.value;
    };
    const set = (id: string, value: NodeData) => changed.set(node(id), value);
    for (const op of operations) {
      switch (op.op) {
        case 'create':
          if (!op.id || next.has(op.id)) throw new Error('Duplicate/empty node');
          next.set(
            op.id,
            new StoredNode({
              id: op.id,
              type: op.type,
              props: {},
              style: {},
              typed: createGeneratedNodeProperties(),
              event: '',
              parent: null,
              children: [],
            }),
          );
          structural = true;
          break;
        case 'property': {
          const old = data(op.id);
          if (op.domain !== 'props' && op.domain !== 'style') throw new Error('Invalid property domain');
          const values = { ...old[op.domain] };
          if (op.remove) delete values[op.name];
          else {
            if (!Object.hasOwn(op, 'value')) throw new Error('Missing property value');
            values[op.name] = op.value!;
          }
          const projection = applyGeneratedNodeProperty(
            old.typed as GeneratedNodeProperties,
            old.type,
            op.domain,
            op.name,
            op.remove ? null : op.value,
          );
          set(op.id, { ...old, [op.domain]: values, typed: projection?.properties ?? old.typed });
          break;
        }
        case 'event':
          set(op.id, { ...data(op.id), event: op.handle });
          break;
        case 'remove': {
          const parent = data(op.parent),
            child = data(op.child),
            index = parent.children.indexOf(op.child);
          if (child.parent !== op.parent || index < 0) throw new Error('Invalid removal');
          set(op.parent, { ...parent, children: parent.children.filter((id) => id !== op.child) });
          set(op.child, { ...child, parent: null });
          structural = true;
          break;
        }
        case 'insert': {
          const parent = data(op.parent),
            child = data(op.child);
          if (
            op.parent === op.child ||
            child.parent !== null ||
            !Number.isInteger(op.index) ||
            op.index < 0 ||
            op.index > parent.children.length
          )
            throw new Error('Invalid insertion');
          const children = [...parent.children];
          children.splice(op.index, 0, op.child);
          set(op.parent, { ...parent, children });
          set(op.child, { ...child, parent: op.parent });
          structural = true;
          break;
        }
        case 'delete': {
          const old = data(op.id);
          if (old.parent !== null || old.children.length) throw new Error('Delete requires detached leaf');
          next.delete(op.id);
          if (root === op.id) root = '';
          structural = true;
          break;
        }
        case 'root':
          root = op.id;
          structural = true;
          break;
        default:
          throw new Error('Unsupported web mutation (layout belongs to CSS)');
      }
    }
    if (structural) {
      const seen = new Set<string>();
      const visit = (id: string, parent: string | null, depth: number) => {
        const value = data(id);
        if (seen.has(id) || depth > 32 || value.parent !== parent) throw new Error('Invalid hierarchy');
        seen.add(id);
        value.children.forEach((child) => visit(child, id, depth + 1));
      };
      if (root) visit(root, null, 0);
      if (seen.size !== next.size || next.size > 1000) throw new Error('Unattached/excess nodes');
    }
    this.nodes = next;
    this.root = root;
    for (const [item, value] of changed) if (next.get(value.id) === item) item.value = value;
    if (structural) this.structure = [...next.values()];
    for (const item of changed.keys()) if (next.get(item.value.id) === item) item.notify();
    if (structural) for (const listener of this.listeners) listener();
  }
}
