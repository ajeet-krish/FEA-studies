import React, { useMemo } from 'react';
import katex from 'katex';

interface MathBlockProps {
  tex: string;
  display?: boolean;
  eqNumber?: string;
  caption?: string;
}

export const MathBlock: React.FC<MathBlockProps> = ({ tex, display = true, eqNumber, caption }) => {
  const html = useMemo(() => {
    try {
      return katex.renderToString(tex, {
        displayMode: display,
        throwOnError: false,
      });
    } catch {
      return tex;
    }
  }, [tex, display]);

  if (!display) {
    return <span dangerouslySetInnerHTML={{ __html: html }} />;
  }

  return (
    <figure className="my-5 min-w-0 max-w-full">
      <div className="flex items-center justify-between gap-4 border-y border-[var(--rule-hairline)]/60 py-3">
        <div
          className="min-w-0 flex-1 overflow-x-auto text-[var(--ink-primary)]"
          dangerouslySetInnerHTML={{ __html: html }}
        />
        {eqNumber && (
          <span className="shrink-0 font-mono text-xs text-[var(--ink-muted)]">({eqNumber})</span>
        )}
      </div>
      {caption && (
        <figcaption className="mt-1.5 font-sans-ui text-xs text-[var(--ink-muted)]">
          {caption}
        </figcaption>
      )}
    </figure>
  );
};
