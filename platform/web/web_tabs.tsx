import { useLayoutEffect, useRef, useState } from 'react';
import type { GeneratedTabsProperties } from './generated_node_properties';

export function WebTabs({
  properties,
  pageCount,
  onChange,
}: {
  properties: GeneratedTabsProperties;
  pageCount: number;
  onChange: (index: number) => void;
}) {
  const titles = properties.titles
    .split(',')
    .map((title) => title.trim())
    .filter(Boolean);
  const tabBarRef = useRef<HTMLDivElement>(null);
  const pagerRef = useRef<HTMLDivElement>(null);
  const [selected, setSelected] = useState(0);
  const selectedIndexRef = useRef(0);

  const select = (next: number) => {
    if (next === selectedIndexRef.current || next < 0 || next >= pageCount) return;
    selectedIndexRef.current = next;
    setSelected(next);
    onChange(next);
  };

  const scrollToPage = (pageIndex: number) => {
    const pagerElement = pagerRef.current!;
    pagerElement.scrollLeft = pageIndex * pagerElement.clientWidth;
    select(pageIndex);
  };

  useLayoutEffect(() => {
    const pagerElement = pagerRef.current!;
    selectedIndexRef.current = Math.max(0, Math.min(properties.selectedIndex, pageCount - 1));
    setSelected(selectedIndexRef.current);
    const align = () => {
      pagerElement.scrollLeft = pagerElement.clientWidth * selectedIndexRef.current;
    };
    align();
    const observer = new ResizeObserver(align);
    observer.observe(pagerElement);

    return () => observer.disconnect();
  }, [properties.selectedIndex, pageCount]);

  useLayoutEffect(() => {
    const tabBarElement = tabBarRef.current!;
    const button = tabBarElement.children[selected] as HTMLElement | undefined;
    if (!button) return;

    const relativeLeft = button.getBoundingClientRect().left - tabBarElement.getBoundingClientRect().left;
    tabBarElement.scrollLeft += relativeLeft - (tabBarElement.clientWidth - button.offsetWidth) / 2;
  }, [selected]);

  return (
    <>
      <div
        role="tablist"
        ref={tabBarRef}
        style={{
          display: 'flex',
          gap: 6,
          padding: '0 12px',
          flexShrink: 0,
          height: Math.max(28, properties.tabBarHeight),
          overflowX: 'auto',
          scrollbarWidth: 'none',
          borderBottom: '1px solid #0001',
        }}
      >
        {Array.from({ length: pageCount }, (_, pageIndex) => (
          <TabButton
            key={pageIndex}
            title={titles[pageIndex] ?? `Tab ${pageIndex + 1}`}
            active={selected === pageIndex}
            properties={properties}
            onSelect={() => scrollToPage(pageIndex)}
          />
        ))}
      </div>
      <div
        ref={pagerRef}
        data-tab-pager=""
        onScrollEnd={(event) => {
          const pagerElement = event.currentTarget;
          if (pagerElement.clientWidth) select(Math.round(pagerElement.scrollLeft / pagerElement.clientWidth));
        }}
        style={{
          display: 'flex',
          flex: '1 1 0',
          minHeight: 0,
          overflowX: 'auto',
          overflowY: 'hidden',
          scrollSnapType: 'x mandatory',
          scrollbarWidth: 'none',
        }}
      />
    </>
  );
}

function TabButton({
  title,
  active,
  properties,
  onSelect,
}: {
  title: string;
  active: boolean;
  properties: GeneratedTabsProperties;
  onSelect: () => void;
}) {
  return (
    <button
      role="tab"
      type="button"
      aria-selected={active}
      onClick={onSelect}
      style={{
        position: 'relative',
        flexShrink: 0,
        padding: '0 10px',
        background: 'transparent',
        border: 0,
        fontFamily: 'inherit',
        fontSize: active ? 16 : 15,
        fontWeight: active ? 700 : 500,
        color: active ? properties.activeTextColor : properties.inactiveTextColor,
      }}
    >
      {title}
      {active && (
        <span
          style={{
            position: 'absolute',
            bottom: 1,
            left: '50%',
            transform: 'translateX(-50%)',
            width: 22,
            height: 3,
            borderRadius: 2,
            background: properties.indicatorColor,
          }}
        />
      )}
    </button>
  );
}
