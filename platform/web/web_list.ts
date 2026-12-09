export interface ListItem {
  id: string;
  key: string;
  type: string;
  estimatedHeight: number;
  estimatedWidth: number;
}

// The List component owns viewport geometry, keyed measurements and idle work.
// DOMRenderer only supplies typed items and retained child hosts.
export class WebList {
  private items: readonly ListItem[] = [];
  private children = new Map<string, HTMLElement>();
  private horizontal = false;
  private lengths = new Map<string, number>();
  private itemPositions = new Map<string, number>();
  private prefix = [0];
  private first = 0;
  private count = 16;
  private frame = 0;
  private disposed = false;
  private crossSize = 0;
  private gap = 0;
  private savedAnchor: ReturnType<WebList['anchor']> | undefined;
  private pageObserver?: IntersectionObserver;
  private pageVisible = true;
  private readonly before = document.createElement('div');
  private readonly after = document.createElement('div');
  private readonly observer = new ResizeObserver(() => this.measure());

  constructor(
    private readonly host: HTMLElement,
    private readonly request: (first: number, count: number) => void,
    tabPage: boolean,
  ) {
    for (const spacer of [this.before, this.after]) {
      spacer.setAttribute('aria-hidden', 'true');
      spacer.style.flexShrink = '0';
    }
    if (tabPage) {
      this.pageVisible = false;
      this.pageObserver = new IntersectionObserver(
        ([entry]) => {
          this.pageVisible = entry.intersectionRect.width > 0 && entry.intersectionRect.height > 0;
          // Release the old page before next-frame requests materialize the new one.
          if (!this.pageVisible && this.count > 0 && !this.disposed) this.request(this.first, 0);
          else this.schedule();
        },
        { threshold: [0, 0.01] },
      );
      this.pageObserver.observe(host);
    }
    host.addEventListener('scroll', this.onScroll, { passive: true });
    this.observer.observe(host);
  }

  update(
    items: readonly ListItem[],
    horizontal: boolean,
    children: Map<string, HTMLElement>,
    first: number,
    count: number,
    gap: number,
  ) {
    const metadataChanged = items !== this.items;
    // Removing the previous window can clamp the DOM offset before this update runs.
    const windowChanged = first !== this.first || count !== this.count;
    const anchor = (metadataChanged || windowChanged ? this.savedAnchor : undefined) ?? this.anchor();
    const crossSize = horizontal ? this.host.clientHeight : this.host.clientWidth;
    const dimensionsChanged = horizontal !== this.horizontal || crossSize !== this.crossSize;
    const orientationChanged = horizontal !== this.horizontal;
    const gapChanged = gap !== this.gap;
    if (dimensionsChanged) this.lengths.clear();

    this.gap = gap;
    this.horizontal = horizontal;
    this.crossSize = crossSize;
    this.items = items;
    this.children = children;
    this.first = first;
    this.count = count;

    if (metadataChanged) {
      this.itemPositions = new Map(items.map((item, index) => [item.id, index]));
      for (const key of this.lengths.keys()) {
        if (!this.itemPositions.has(key)) this.lengths.delete(key);
      }
    }
    if (metadataChanged || dimensionsChanged || gapChanged) this.rebuild();
    this.attach();
    if (orientationChanged) {
      this.host.scrollLeft = 0;
      this.host.scrollTop = 0;
    } else {
      this.restore(anchor);
    }

    this.savedAnchor = this.anchor();
    this.observer.disconnect();
    this.observer.observe(this.host);
    for (const child of children.values()) this.observer.observe(child);
    this.schedule();
  }

  private get scrollOffset() {
    return this.horizontal ? this.host.scrollLeft : this.host.scrollTop;
  }

  private indexAt(offset: number) {
    let low = 0;
    let high = this.items.length;
    while (low < high) {
      const mid = (low + high) >>> 1;
      if (this.prefix[mid + 1] <= offset) low = mid + 1;
      else high = mid;
    }
    return Math.min(low, Math.max(0, this.items.length - 1));
  }

  private anchor() {
    const index = this.indexAt(this.scrollOffset);
    return { id: this.items[index]?.id, distance: this.scrollOffset - (this.prefix[index] ?? 0), index };
  }

  private restore(anchor: ReturnType<WebList['anchor']>) {
    if (!anchor.id || !this.items.length) return;
    const index = this.itemPositions.get(anchor.id) ?? Math.min(anchor.index, this.items.length - 1);
    const offset = Math.max(0, this.prefix[index] + anchor.distance);
    if (this.horizontal) this.host.scrollLeft = offset;
    else this.host.scrollTop = offset;
  }

  private rebuild() {
    this.prefix = [0];
    for (const [index, item] of this.items.entries()) {
      const estimate = this.horizontal ? item.estimatedWidth : item.estimatedHeight;
      const gap = index < this.items.length - 1 ? this.gap : 0;
      this.prefix.push(this.prefix.at(-1)! + (this.lengths.get(item.id) ?? Math.max(1, estimate || 44)) + gap);
    }
  }

  private attach() {
    const stop = Math.min(this.items.length, this.first + this.count);
    this.host.style.gap = '0px';
    this.host.style.overflowAnchor = 'none';
    const visible = this.items.slice(this.first, stop).flatMap((item, index) => {
      const child = this.children.get(item.id);
      if (!child) return [];
      child.style.flexShrink = '0';
      const gap = this.first + index < this.items.length - 1 ? this.gap : 0;
      child.style.marginRight = this.horizontal ? `${gap}px` : '0px';
      child.style.marginBottom = this.horizontal ? '0px' : `${gap}px`;
      return [child];
    });
    const axis = this.horizontal ? 'width' : 'height';
    for (const spacer of [this.before, this.after]) {
      spacer.style.width = this.horizontal ? '0px' : '100%';
      spacer.style.height = this.horizontal ? '100%' : '0px';
    }
    this.before.style[axis] = `${this.prefix[Math.min(this.first, this.items.length)]}px`;
    this.after.style[axis] = `${this.prefix.at(-1)! - this.prefix[stop]}px`;

    const ordered = [this.before, ...visible, this.after];
    const keep = new Set(ordered);
    for (const child of Array.from(this.host.children)) {
      if (!keep.has(child as HTMLElement)) child.remove();
    }
    ordered.forEach((child, index) => {
      if (this.host.children.item(index) !== child) this.host.insertBefore(child, this.host.children.item(index));
    });
  }

  private measure() {
    if (this.disposed) return;
    const anchor = this.anchor();
    let changed = false;
    for (const [id, host] of this.children) {
      if (host.parentElement !== this.host) continue;
      const rect = host.getBoundingClientRect();
      const length = this.horizontal ? rect.width : rect.height;
      if (length > 0 && Math.abs((this.lengths.get(id) ?? 0) - length) > 0.5) {
        this.lengths.set(id, length);
        changed = true;
      }
    }
    if (changed) {
      this.rebuild();
      this.attach();
      this.restore(anchor);
      this.savedAnchor = this.anchor();
      this.schedule();
    }
  }

  private readonly onScroll = () => {
    this.savedAnchor = this.anchor();
    this.schedule();
  };

  private schedule() {
    if (this.frame || this.disposed) return;
    this.frame = requestAnimationFrame(() => {
      this.frame = 0;
      if (!this.items.length) return;
      const first = this.indexAt(this.scrollOffset);
      const last = this.indexAt(this.scrollOffset + (this.horizontal ? this.host.clientWidth : this.host.clientHeight));
      const visibleCount = last - first + 1;
      const count = this.pageVisible ? Math.min(32, this.items.length, visibleCount + 4) : 0;
      const leadingBuffer = Math.min(2, Math.max(0, count - visibleCount));
      const start = Math.min(this.items.length - count, Math.max(0, first - leadingBuffer));
      if (start !== this.first || count !== this.count) this.request(start, count);
    });
  }

  dispose() {
    this.disposed = true;
    this.pageObserver?.disconnect();
    cancelAnimationFrame(this.frame);
    this.observer.disconnect();
    this.host.removeEventListener('scroll', this.onScroll);
    this.before.remove();
    this.after.remove();
  }
}
