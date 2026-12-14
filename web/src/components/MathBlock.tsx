import React, { useMemo } from 'react';
import katex from 'katex';

interface MathBlockProps {
  tex: string;
  display?: boolean;
  caption?: string;
}

export const MathBlock: React.FC<MathBlockProps> = ({ tex, display = true, caption }) => {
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
    <div className="my-3 min-w-0 max-w-full rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-subtle)]/40 px-3 py-3 sm:px-4">
      <div
        className="min-w-0 max-w-full overflow-x-auto text-[var(--text-primary)]"
        dangerouslySetInnerHTML={{ __html: html }}
      />
      {caption && (
        <div className="mt-1.5 border-t border-[var(--border-hairline)] pt-1.5 text-xs text-[var(--text-muted)]">
          {caption}
        </div>
      )}
    </div>
  );
};
