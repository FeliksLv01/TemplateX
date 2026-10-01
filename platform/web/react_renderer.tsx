import {
  Component,
  memo,
  useLayoutEffect,
  useMemo,
  useRef,
  useSyncExternalStore,
  type ComponentType,
  type ReactNode,
} from 'react';
import { createPortal } from 'react-dom';
import { ComponentRegistry, textStyle, type FrameNode } from './dom_runtime';
import { NodeStore, StoredNode, type NodeData } from './node_store';
import { browserImageLoader } from './image';
import { applyBorderStyle, isBorderStyleKey } from './border_style';
import { selectButtonProperties, selectImageProperties, selectTextProperties } from './generated_node_properties';
import { generatedComponent } from './generated_components';

type Registry = ComponentRegistry<ComponentType<{ node: FrameNode }>>;
type RendererProps = {
  store: NodeStore;
  registry: Registry;
  onAction: (handle: string, payload?: unknown) => void;
  onListWindow?: (id: string, first: number, count: number) => void;
  a2ui?: boolean;
  onError: (error: Error) => void;
};
class RenderBoundary extends Component<{ onError: (error: Error) => void; children: ReactNode }, { failed: boolean }> {
  state = { failed: false };
  static getDerivedStateFromError() {
    return { failed: true };
  }
  componentDidCatch(error: Error) {
    this.props.onError(error);
  }
  render() {
    return this.state.failed ? null : this.props.children;
  }
}
export function DOMRenderer(props: RendererProps) {
  return (
    <RenderBoundary onError={props.onError}>
      <NodeRenderer {...props} />
    </RenderBoundary>
  );
}
const isContainer = (type: string) => type === 'List' || !!generatedComponent(type)?.children;
function resolved(data: NodeData): FrameNode {
  const base: FrameNode = {
    id: data.id,
    type: data.type,
    props: data.props,
    typed: data.typed,
    text: '',
    action: data.event,
    disabled: false,
    fontSize: 15,
    fontWeight: 400,
    maxLines: 0,
    style: data.style as unknown as FrameNode['style'],
    children: [],
  };
  if (data.type === 'Text') {
    const parameters = selectTextProperties(data.typed);
    return {
      ...base,
      text: parameters.text,
      fontSize: parameters.fontSize,
      fontWeight: parameters.fontWeight,
      maxLines: parameters.maxLines,
    };
  }
  if (data.type === 'Button') {
    const parameters = selectButtonProperties(data.typed);
    return {
      ...base,
      text: parameters.text,
      disabled: parameters.disabled,
      fontSize: parameters.fontSize,
      fontWeight: parameters.fontWeight,
      maxLines: parameters.maxLines,
    };
  }
  if (data.type === 'Image') {
    const parameters = selectImageProperties(data.typed);
    return {
      ...base,
      url: parameters.url,
      description: parameters.description,
      fit: parameters.fit,
      placeholder: parameters.placeholder,
    };
  }
  return base;
}
const Paint = memo(function Paint({
  node,
  host,
  store,
  registry,
  onAction,
  onListWindow,
  a2ui,
}: {
  node: StoredNode;
  host: HTMLElement;
  store: NodeStore;
  registry: Registry;
  onAction: (handle: string, payload?: unknown) => void;
  onListWindow?: (id: string, first: number, count: number) => void;
  a2ui: boolean;
}) {
  const data = useSyncExternalStore(node.subscribe, node.snapshot),
    spec = resolved(data);
  const Custom = registry.get(data.type);
  const customMount = useMemo(() => document.createElement('div'), [host]);
  useLayoutEffect(() => {
    if (!Custom || !isContainer(data.type)) return;
    customMount.style.display = 'contents';
    host.appendChild(customMount);
    return () => customMount.remove();
  }, [Custom, data.type, host, customMount]);
  useLayoutEffect(() => {
    if (data.type !== 'List' || data.props.virtualList !== true || !onListWindow) return;
    const items = Array.isArray(data.props.listItems) ? data.props.listItems : [];
    const horizontal = data.props.orientation === 'horizontal';
    const lengths = items.map((item) =>
      typeof item === 'object' &&
      item !== null &&
      !Array.isArray(item) &&
      typeof item[horizontal ? 'estimatedWidth' : 'estimatedHeight'] === 'number'
        ? Number(item[horizontal ? 'estimatedWidth' : 'estimatedHeight'])
        : 44,
    );
    let requested = -1;
    const request = () => {
      let offset = horizontal ? host.scrollLeft : host.scrollTop;
      let index = 0;
      while (index < lengths.length - 1 && offset >= lengths[index]) offset -= lengths[index++];
      const first = Math.floor(index / 8) * 8;
      if (first !== requested) {
        requested = first;
        onListWindow(data.id, first, 16);
      }
    };
    host.addEventListener('scroll', request, { passive: true });
    return () => host.removeEventListener('scroll', request);
  }, [data.id, data.type, data.props.virtualList, data.props.listItems, host, onListWindow]);
  useLayoutEffect(() => {
    host.dataset.id = data.id;
    host.className =
      'node ' +
      (data.type === 'Button'
        ? 'button'
        : data.type === 'Text'
          ? 'text'
          : data.type === 'Image'
            ? 'image'
            : data.type === 'Card'
              ? 'surface-card'
              : data.id.endsWith('/row')
                ? 'row'
                : 'container') +
      ' ' +
      data.id.split('/').at(-1) +
      (data.id === 'refresh' ? ' secondary' : '');
    host.style.cssText = '';
    const style: Record<string, unknown> = {
      ...data.style,
      minWidth: data.style.minWidth ?? 0,
      ...(isContainer(data.type) ? { display: 'flex' } : {}),
      ...(data.type === 'List' && data.props.virtualList
        ? data.props.orientation === 'horizontal'
          ? { overflowX: 'auto', overflowY: 'hidden' }
          : { overflowY: 'auto' }
        : {}),
      ...(data.type === 'Text' || data.type === 'Button' ? textStyle(spec) : {}),
      ...(data.type === 'Text' && data.style.color === undefined ? { color: '#000000' } : {}),
    };
    delete style.boxShadow;
    if (data.typed.boxShadow)
      style.boxShadow =
        data.typed.boxShadow
          .map(
            (layer) =>
              `${layer.inset ? 'inset ' : ''}${layer.x}px ${layer.y}px ${layer.blur}px ${layer.spread}px ${layer.color}`,
          )
          .join(', ') || 'none';
    delete style.maxLines;
    for (const [key, value] of Object.entries(style)) {
      if (
        value === undefined ||
        value === null ||
        isBorderStyleKey(key) ||
        (['width', 'height', 'minWidth', 'minHeight', 'maxWidth', 'maxHeight'].includes(key) && value === 'auto')
      )
        continue;
      const cssKey = key.replace(/[A-Z]/g, (letter) => '-' + letter.toLowerCase()).replace(/^webkit-/, '-webkit-');
      const borderShorthand = /^border(Top|Right|Bottom|Left)?$/.test(key) && typeof value === 'string';
      host.style.setProperty(
        cssKey,
        borderShorthand
          ? value.replace(/^([0-9]+(?:\.[0-9]+)?)(\s+)/, '$1px$2')
          : key === 'aspectRatio' && typeof value === 'number'
            ? `${value} / 1`
            : typeof value === 'number' &&
                !['flexGrow', 'flexShrink', 'aspectRatio', 'fontWeight', 'opacity', 'zIndex'].includes(key)
              ? value + 'px'
              : String(value),
      );
    }
    applyBorderStyle(host, data.typed);
    if (host instanceof HTMLImageElement) {
      host.style.objectFit = spec.fit === 'scaleDown' ? 'scale-down' : (spec.fit ?? '');
      host.style.backgroundImage = spec.placeholder ? `url(${JSON.stringify(spec.placeholder)})` : '';
      host.style.backgroundPosition = 'center';
      host.style.backgroundRepeat = 'no-repeat';
      host.style.backgroundSize = spec.fit === 'contain' ? 'contain' : 'cover';
    }
  }, [data.style, data.id, data.type, data.typed, host]);
  useLayoutEffect(() => {
    if (host instanceof HTMLButtonElement) {
      host.disabled = spec.disabled || (!data.event && !a2ui);
    }
    host.onclick =
      data.event || (a2ui && host instanceof HTMLButtonElement)
        ? (event) => {
            event.stopPropagation();
            if (store.get(data.id) === node && !spec.disabled) onAction(a2ui ? data.id : node.value.event);
          }
        : null;
    return () => {
      host.onclick = null;
    };
  }, [data.event, data.typed, data.id, host, store, node, onAction, a2ui]);
  useLayoutEffect(() => {
    if (host instanceof HTMLImageElement) {
      host.alt = spec.description ?? '';
      host.referrerPolicy = 'no-referrer';
    }
  }, [host, spec.description]);
  useLayoutEffect(() => {
    if (!(host instanceof HTMLImageElement)) return;
    host.removeAttribute('src');
    const url = spec.url;
    if (!url) return;
    host.onload = () => {
      const handle = selectImageProperties(node.value.typed).loadAction;
      if (store.get(data.id) === node && host.getAttribute('src') === url && typeof handle === 'string' && handle)
        onAction(handle, { url, width: host.naturalWidth, height: host.naturalHeight });
    };
    host.onerror = () => {
      const handle = selectImageProperties(node.value.typed).errorAction;
      if (store.get(data.id) === node && host.getAttribute('src') === url && typeof handle === 'string' && handle)
        onAction(handle, { url });
    };
    const cancel = browserImageLoader.load(url, host);
    return () => {
      host.onload = null;
      host.onerror = null;
      cancel();
    };
  }, [host, spec.url, store, node, data.id, onAction]);
  if (data.type === 'Image') return null;
  return createPortal(
    Custom ? <Custom node={spec} /> : isContainer(data.type) ? null : spec.text,
    Custom && isContainer(data.type) ? customMount : host,
  );
});

// React owns each node's contents, not the engine hierarchy. Keeping portals in
// one flat list preserves both React state and DOM identity when parents change.
function NodeRenderer({ store, registry, onAction, onListWindow, a2ui = false }: RendererProps) {
  const nodes = useSyncExternalStore(store.subscribe, store.snapshot);
  const mount = useRef<HTMLDivElement>(null);
  const hosts = useMemo(() => new Map<StoredNode, HTMLElement>(), [store]);
  const spacers = useMemo(() => new Map<StoredNode, [HTMLElement, HTMLElement]>(), [store]);
  const entries = nodes.map((node) => {
    let host = hosts.get(node);
    if (!host) {
      const type = node.value.type;
      if (!isContainer(type) && !['Text', 'Button', 'Image'].includes(type) && !registry.get(type))
        throw new Error(`Missing web component: ${type}`);
      host = document.createElement(type === 'Button' ? 'button' : type === 'Image' ? 'img' : 'div');
      hosts.set(node, host);
    }
    return { node, host };
  });
  useLayoutEffect(() => {
    const active = new Set(nodes);
    for (const [node, host] of hosts)
      if (!active.has(node)) {
        host.remove();
        hosts.delete(node);
        spacers.get(node)?.forEach((spacer) => spacer.remove());
        spacers.delete(node);
      }
    const attach = (parent: HTMLElement, ids: readonly string[]) => {
      ids.forEach((id, index) => {
        const host = hosts.get(store.get(id)!)!;
        const current = parent.children.item(index);
        if (current !== host) parent.insertBefore(host, current);
      });
    };
    for (const { node, host } of entries)
      if (isContainer(node.value.type)) {
        const data = node.value;
        if (data.type === 'List' && data.props.virtualList === true && Array.isArray(data.props.listItems)) {
          let pair = spacers.get(node);
          if (!pair) {
            pair = [document.createElement('div'), document.createElement('div')];
            pair.forEach((spacer) => {
              spacer.setAttribute('aria-hidden', 'true');
              spacer.style.flexShrink = '0';
            });
            spacers.set(node, pair);
          }
          const items = data.props.listItems as Array<{
            id: string;
            estimatedHeight?: number;
            estimatedWidth?: number;
          }>;
          const horizontal = data.props.orientation === 'horizontal';
          const first = Math.max(
            0,
            items.findIndex((item) => data.children.includes(item.id)),
          );
          const end = first + data.children.length;
          const length = (start: number, stop: number) =>
            items
              .slice(start, stop)
              .reduce(
                (sum, item) =>
                  sum +
                  (typeof item[horizontal ? 'estimatedWidth' : 'estimatedHeight'] === 'number'
                    ? Number(item[horizontal ? 'estimatedWidth' : 'estimatedHeight'])
                    : 44),
                0,
              );
          for (const spacer of pair) {
            spacer.style.width = horizontal ? '0px' : '100%';
            spacer.style.height = horizontal ? '100%' : '0px';
          }
          pair[0].style[horizontal ? 'width' : 'height'] = `${length(0, first)}px`;
          pair[1].style[horizontal ? 'width' : 'height'] = `${length(end, items.length)}px`;
          const children = [pair[0], ...data.children.map((id) => hosts.get(store.get(id)!)!), pair[1]];
          children.forEach((child, index) => {
            if (host.children.item(index) !== child) host.insertBefore(child, host.children.item(index));
          });
        } else attach(host, data.children);
      }
    if (mount.current) attach(mount.current, store.rootId ? [store.rootId] : []);
  }, [nodes, store, hosts, spacers]);
  useLayoutEffect(
    () => () => {
      for (const host of hosts.values()) host.remove();
      hosts.clear();
    },
    [hosts],
  );
  return (
    <div ref={mount} style={{ display: 'contents' }}>
      {entries.map(({ node, host }) => (
        <Paint
          key={node.value.id}
          node={node}
          host={host}
          store={store}
          registry={registry}
          onAction={onAction}
          onListWindow={onListWindow}
          a2ui={a2ui}
        />
      ))}
    </div>
  );
}
