import React from 'react';
import type { RichSpans } from './rich_spans';

export function RichText({ spans, onAction }: { spans: RichSpans; onAction: (action: string) => void }) {
  return (
    <>
      {spans.map((span, index) => {
        const activate = span.action
          ? (event: React.MouseEvent | React.KeyboardEvent) => {
              event.stopPropagation();
              onAction(span.action!);
            }
          : undefined;
        const events = activate
          ? {
              role: 'button',
              tabIndex: 0,
              onClick: activate,
              onKeyDown: (event: React.KeyboardEvent) => {
                if (event.key === 'Enter' || event.key === ' ') {
                  event.preventDefault();
                  activate(event);
                }
              },
            }
          : {};
        if (span.type === 'image')
          return (
            <img
              key={index}
              alt=""
              src={span.url || undefined}
              {...events}
              style={{
                width: span.width,
                height: span.height,
                marginLeft: span.marginLeft,
                marginRight: span.marginRight,
                verticalAlign: span.align === 'center' ? 'middle' : (span.align ?? 'baseline'),
              }}
            />
          );
        return (
          <span
            key={index}
            {...events}
            style={{
              color: span.color,
              backgroundColor: span.backgroundColor,
              fontSize: span.fontSize,
              fontWeight: span.fontWeight,
              fontStyle: span.italic ? 'italic' : undefined,
              borderRadius: span.borderRadius,
              textDecoration:
                [span.underline ? 'underline' : '', span.strikethrough ? 'line-through' : ''].join(' ').trim() ||
                undefined,
            }}
          >
            {span.text}
          </span>
        );
      })}
    </>
  );
}
