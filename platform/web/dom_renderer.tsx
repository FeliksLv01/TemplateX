import { configureSlider, configureSwitch, controlColors, observeControl } from './web_controls';
import { WebCheckBox } from './web_check_box';
import { checkBoxColors } from './check_box_spec';
import { RichText } from './rich_text';
import { WebTextField } from './web_text_field';
import { WebTabs } from './web_tabs';
import { WebList, type ListItem } from './web_list';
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
import { ComponentRegistry, textStyle, type RenderNode } from './template_engine';
import { NodeStore, StoredNode, type NodeData } from './node_store';
import type { ImageLoader } from './image_loader';
import { ServiceCenter } from './service_center';
import { applyBorderStyle, isBorderStyleKey } from './border_style';
import {
  selectButtonProperties,
  selectTextFieldProperties,
  selectCheckBoxProperties,
  selectSwitchProperties,
  selectSliderProperties,
  selectImageProperties,
  selectTextProperties,
  selectScrollProperties,
  selectListProperties,
  selectTabsProperties,
} from './generated_node_properties';
import { generatedComponent } from './generated_components';

type Registry = ComponentRegistry<
  ComponentType<{ node: RenderNode; emitEvent?: (name: string, payload?: Record<string, unknown>) => void }>
>;
type RendererProps = {
  imageLoader?: ImageLoader;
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
function resolved(data: NodeData): RenderNode {
  const base: RenderNode = {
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
    style: data.style as unknown as RenderNode['style'],
    children: [],
  };
  if (data.type === 'RichText')
    return { ...base, fontSize: data.typed.fontSize, fontWeight: data.typed.fontWeight, maxLines: data.typed.maxLines };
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
  list,
  imageLoader,
  childHost,
}: {
  node: StoredNode;
  host: HTMLElement;
  store: NodeStore;
  registry: Registry;
  onAction: (handle: string, payload?: unknown) => void;
  onListWindow?: (id: string, first: number, count: number) => void;
  a2ui: boolean;
  list?: WebList;
  imageLoader: ImageLoader;
  childHost: (id: string) => HTMLElement | undefined;
}) {
  const data = useSyncExternalStore(node.subscribe, node.snapshot),
    spec = resolved(data);
  const action = useRef(onAction);
  const paintedStyle = useRef(new Set<string>());
  action.current = onAction;
  const Custom = registry.get(data.type);
  const isCustomContainer = !!Custom && registry.isContainer(data.type);
  const customMount = useMemo(() => document.createElement('div'), [host]);
  useLayoutEffect(() => {
    if (!Custom || (!isContainer(data.type) && !isCustomContainer)) return;
    customMount.style.display = 'contents';
    host.appendChild(customMount);
    return () => customMount.remove();
  }, [Custom, data.type, host, customMount, isCustomContainer]);
  useLayoutEffect(() => {
    host.dataset.id = data.id;
    host.className =
      'node ' +
      (data.type === 'CheckBox'
        ? 'tx-checkbox'
        : data.type === 'Button'
          ? 'button'
          : data.type === 'Text' || data.type === 'RichText'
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
      (data.id === 'refresh' ? ' secondary' : '') +
      ((data.type === 'Scroll' && !selectScrollProperties(data.typed).scrollBarEnable) ||
      (data.type === 'List' && !selectListProperties(data.typed).scrollBarEnable)
        ? ' tx-hide-scrollbar'
        : '');
    const style: Record<string, unknown> = {
      ...(data.type === 'Divider'
        ? {
            [data.typed.axis === 'vertical' || data.typed.dividerOrientation === 'vertical' ? 'width' : 'height']:
              data.typed.thickness,
            backgroundColor: data.typed.dividerColor,
          }
        : {}),
      ...data.style,
      boxSizing: 'border-box',
      minWidth: data.style.minWidth ?? 0,
      ...(isContainer(data.type) ? { display: data.style.display ?? 'flex' } : {}),
      ...(data.parent && ['Scroll', 'List'].includes(store.get(data.parent)?.value.type ?? '')
        ? { flexShrink: 0 }
        : {}),
      ...(data.type === 'Tabs' ? { flexDirection: 'column', overflow: 'hidden' } : {}),
      ...(data.parent && store.get(data.parent)?.value.type === 'Tabs'
        ? { flex: '0 0 100%', height: '100%', scrollSnapAlign: 'start' }
        : {}),
      ...(data.type === 'Scroll'
        ? selectScrollProperties(data.typed).orientation === 'horizontal'
          ? { overflowX: 'auto', overflowY: 'hidden' }
          : { overflowY: 'auto', overflowX: 'hidden' }
        : {}),
      ...(data.type === 'List' && data.props.virtualList
        ? selectListProperties(data.typed).orientation === 'horizontal'
          ? { overflowX: 'auto', overflowY: 'hidden', overscrollBehaviorX: 'contain' }
          : { overflowY: 'auto', overflowX: 'hidden' }
        : {}),
      ...(data.type === 'RichText' || data.type === 'Text' || data.type === 'Button' ? textStyle(spec) : {}),
      ...(data.style.display === 'none' ? { display: 'none' } : {}),
      // Button titles match native UIButton / Android Button alignment.
      ...(data.type === 'Button'
        ? {
            display: data.style.display === 'none' ? 'none' : 'flex',
            alignItems: 'center',
            justifyContent: 'center',
            boxSizing: 'border-box',
            textAlign: 'center',
          }
        : {}),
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
    const currentStyle = new Set<string>();
    for (const [key, value] of Object.entries(style)) {
      if (
        value === undefined ||
        value === null ||
        isBorderStyleKey(key) ||
        checkBoxColors.has(key) ||
        controlColors.has(key) ||
        (['width', 'height', 'minWidth', 'minHeight', 'maxWidth', 'maxHeight'].includes(key) && value === 'auto')
      )
        continue;
      const cssKey = key.replace(/[A-Z]/g, (letter) => '-' + letter.toLowerCase()).replace(/^webkit-/, '-webkit-');
      currentStyle.add(cssKey);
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
    for (const key of paintedStyle.current) if (!currentStyle.has(key)) host.style.removeProperty(key);
    paintedStyle.current = currentStyle;
    applyBorderStyle(host, data.typed);
    if (host instanceof HTMLInputElement) {
      host.style.fontFamily = 'inherit';
      host.style.boxSizing = 'border-box';
      if (data.style.minHeight === undefined) host.style.minHeight = '0';
    }
    if (host instanceof HTMLImageElement) {
      host.style.objectFit = spec.fit === 'scaleDown' ? 'scale-down' : (spec.fit ?? '');
      host.style.backgroundImage = spec.placeholder ? `url(${JSON.stringify(spec.placeholder)})` : '';
      host.style.backgroundPosition = 'center';
      host.style.backgroundRepeat = 'no-repeat';
      host.style.backgroundSize = spec.fit === 'contain' ? 'contain' : 'cover';
    }
  }, [data.style, data.id, data.type, data.parent, data.typed, host, store]);
  useLayoutEffect(() => {
    if (!list || !Array.isArray(data.props.listItems)) return;
    // New child portals paint in this commit. Update spacers after their styles
    // are applied so the browser cannot clamp the offset to an empty window.
    let cancelled = false;
    queueMicrotask(() => {
      if (cancelled) return;
      list.update(
        data.props.listItems as unknown as ListItem[],
        selectListProperties(data.typed).orientation === 'horizontal',
        new Map(
          data.children.flatMap((id) => {
            const host = childHost(id);
            return host ? [[id, host] as const] : [];
          }),
        ),
        Number(data.props.windowFirst ?? 0),
        Number(data.props.windowCount ?? 16),
        selectListProperties(data.typed).gap,
      );
    });
    return () => {
      cancelled = true;
    };
  }, [list, data.props, data.children, data.typed, childHost]);

  useLayoutEffect(() => {
    if (['CheckBox', 'Switch', 'Slider'].includes(data.type)) return;
    if (host instanceof HTMLButtonElement) {
      host.type = 'button';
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
    let active = true;
    host.onload = () => {
      const handle = selectImageProperties(node.value.typed).loadAction;
      if (active && store.get(data.id) === node && node.value.typed.url === url && typeof handle === 'string' && handle)
        action.current(handle, { url, width: host.naturalWidth, height: host.naturalHeight });
    };
    host.onerror = () => {
      const handle = selectImageProperties(node.value.typed).errorAction;
      if (active && store.get(data.id) === node && node.value.typed.url === url && typeof handle === 'string' && handle)
        action.current(handle, { url });
    };
    const { fit, placeholder } = selectImageProperties(node.value.typed);
    const cancel = imageLoader.load(url, host, { fit, placeholder });
    return () => {
      active = false;
      host.onload = null;
      host.onerror = null;
      cancel();
    };
  }, [host, spec.url, store, node, data.id, imageLoader]);
  useLayoutEffect(() => {
    if (data.type === 'Divider') {
      host.setAttribute('role', 'separator');
      host.setAttribute(
        'aria-orientation',
        data.typed.axis === 'vertical' || data.typed.dividerOrientation === 'vertical' ? 'vertical' : 'horizontal',
      );
    }
    if (!(host instanceof HTMLInputElement)) return;
    if (data.type === 'Switch') configureSwitch(host, selectSwitchProperties(data.typed));
    if (data.type === 'Slider') configureSlider(host, selectSliderProperties(data.typed));
  }, [host, data.type, data.typed]);
  useLayoutEffect(() => {
    if (!(host instanceof HTMLInputElement) || !['Switch', 'Slider'].includes(data.type)) return;
    const slider = data.type === 'Slider';
    return observeControl(host, slider, (finished) => {
      if (host.disabled || store.get(node.value.id) !== node) return;
      const handle = finished ? node.value.typed.changeEndAction : node.value.typed.changeAction;
      if (handle) action.current(handle, slider ? { value: host.valueAsNumber } : { checked: host.checked });
    });
  }, [host, store, node, data.type]);
  const checkbox = useRef<WebCheckBox | null>(null);
  useLayoutEffect(() => {
    if (data.type !== 'CheckBox' || !(host instanceof HTMLButtonElement)) return;
    const field = new WebCheckBox(host, (checked) => {
      const handle = selectCheckBoxProperties(node.value.typed).changeAction;
      if (store.get(node.value.id) === node && handle) action.current(handle, { checked, indeterminate: false });
    });
    checkbox.current = field;
    return () => {
      field.dispose();
      checkbox.current = null;
    };
  }, [host, store, node, data.type]);
  useLayoutEffect(() => {
    if (data.type === 'CheckBox') checkbox.current?.configure(selectCheckBoxProperties(data.typed));
  }, [data.typed, data.type]);
  const textField = useRef<WebTextField | null>(null);
  useLayoutEffect(() => {
    if (data.type !== 'TextField' || !(host instanceof HTMLInputElement)) return;
    const field = new WebTextField(host, (payload) => {
      const handle = selectTextFieldProperties(node.value.typed).inputAction;
      if (store.get(node.value.id) !== node || !handle) return false;
      action.current(handle, payload);
      return true;
    });
    textField.current = field;
    return () => {
      field.dispose();
      textField.current = null;
    };
  }, [host, store, node, data.type]);
  useLayoutEffect(() => {
    if (data.type === 'TextField') textField.current?.configure(selectTextFieldProperties(data.typed));
  }, [data.typed]);
  if (
    ['CheckBox', 'Switch', 'Slider', 'Divider'].includes(data.type) ||
    data.type === 'Image' ||
    data.type === 'TextField'
  )
    return null;
  if (data.type === 'Tabs')
    return createPortal(
      <WebTabs
        properties={selectTabsProperties(data.typed)}
        pageCount={data.children.length}
        onChange={(index) => {
          const handle = node.value.typed.changeAction;
          if (handle && store.get(data.id) === node) action.current(handle, { index });
        }}
      />,
      host,
    );
  if (data.type === 'RichText')
    return createPortal(<RichText spans={data.typed.spans ?? []} onAction={onAction} />, host);
  return createPortal(
    Custom ? (
      <Custom
        node={spec}
        emitEvent={(eventName, payload) => {
          if (store.get(data.id) === node && eventName) action.current(`custom:${data.id}:${eventName}`, payload ?? {});
        }}
      />
    ) : isContainer(data.type) ? null : (
      spec.text
    ),
    Custom && (isContainer(data.type) || isCustomContainer) ? customMount : host,
  );
});

// React owns each node's contents, not the engine hierarchy. Keeping portals in
// one flat list preserves both React state and DOM identity when parents change.
function NodeRenderer({
  imageLoader = ServiceCenter.imageLoader,
  store,
  registry,
  onAction,
  onListWindow,
  a2ui = false,
}: RendererProps) {
  const nodes = useSyncExternalStore(store.subscribe, store.snapshot);
  const mount = useRef<HTMLDivElement>(null);
  const hosts = useMemo(() => new Map<StoredNode, HTMLElement>(), [store]);
  const lists = useMemo(() => new Map<StoredNode, WebList>(), [store]);
  const childHost = useMemo(
    () => (id: string) => {
      const node = store.get(id);
      return node ? hosts.get(node) : undefined;
    },
    [store, hosts],
  );
  const entries = nodes.map((node) => {
    let host = hosts.get(node);
    if (!host) {
      const type = node.value.type;
      if (
        !isContainer(type) &&
        !['RichText', 'Text', 'Button', 'Image', 'TextField', 'CheckBox', 'Divider', 'Switch', 'Slider'].includes(
          type,
        ) &&
        !registry.get(type)
      )
        throw new Error(`Missing web component: ${type}`);
      host = document.createElement(
        type === 'Button' || type === 'CheckBox'
          ? 'button'
          : type === 'Image'
            ? 'img'
            : ['TextField', 'Switch', 'Slider'].includes(type)
              ? 'input'
              : 'div',
      );
      hosts.set(node, host);
    }
    if (node.value.type === 'List' && node.value.props.virtualList === true && !lists.has(node))
      lists.set(
        node,
        new WebList(
          host,
          (first, count) => onListWindow?.(node.value.id, first, count),
          store.get(node.value.parent ?? '')?.value.type === 'Tabs',
        ),
      );
    return { node, host, list: lists.get(node) };
  });
  useLayoutEffect(() => {
    const active = new Set(nodes);
    for (const [node, host] of hosts)
      if (!active.has(node)) {
        host.remove();
        hosts.delete(node);
        lists.get(node)?.dispose();
        lists.delete(node);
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
          // The subscribed List component owns its mounted window.
        } else {
          attach(
            data.type === 'Tabs' ? host.querySelector<HTMLElement>(':scope > [data-tab-pager]')! : host,
            data.children,
          );
          if (data.type === 'Scroll') for (const id of data.children) hosts.get(store.get(id)!)!.style.flexShrink = '0';
        }
      }
    if (mount.current) attach(mount.current, store.rootId ? [store.rootId] : []);
  }, [nodes, store, hosts, lists, onListWindow]);
  useLayoutEffect(
    () => () => {
      for (const list of lists.values()) list.dispose();
      lists.clear();
      for (const host of hosts.values()) host.remove();
      hosts.clear();
    },
    [hosts, lists],
  );
  return (
    <div ref={mount} style={{ display: 'contents' }}>
      {entries.map(({ node, host, list }) => (
        <Paint
          list={list}
          imageLoader={imageLoader}
          childHost={childHost}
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
