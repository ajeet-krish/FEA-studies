import React, { useEffect, useState } from 'react';
import { Download, FileCode2, Maximize2, Printer, X } from 'lucide-react';

export const MonographChapter: React.FC<{
  chapterLabel: string;
  title: string;
  lead?: string;
  children: React.ReactNode;
}> = ({ chapterLabel, title, lead, children }) => (
  <article className="prose-monograph space-y-8">
    <header className="mx-auto max-w-[74ch] border-b-2 border-[var(--rule-strong)] pb-6">
      <div className="font-mono text-xs uppercase tracking-widest text-[var(--accent-blueprint)]">
        {chapterLabel}
      </div>
      <h1 className="mt-2 font-serif-body text-3xl font-semibold tracking-tight text-[var(--ink-primary)] sm:text-4xl sm:leading-[1.15]">
        {title}
      </h1>
      {lead && (
        <p className="mt-4 font-serif-body text-lg leading-relaxed text-[var(--ink-secondary)]">
          {lead}
        </p>
      )}
    </header>
    {children}
  </article>
);

export const ProseColumn: React.FC<{ children: React.ReactNode }> = ({ children }) => (
  <div className="mx-auto max-w-[74ch] space-y-5">{children}</div>
);

export const WideBand: React.FC<{ children: React.ReactNode }> = ({ children }) => (
  <div className="mx-auto max-w-5xl space-y-4">{children}</div>
);

export const StudyMetadataStrip: React.FC<{
  cadFile?: string;
  driverFile: string;
  meshSummary: string;
  solverSummary: string;
}> = ({ cadFile, driverFile, meshSummary, solverSummary }) => (
  <div className="no-print mx-auto max-w-[74ch] flex flex-wrap items-center justify-between gap-3 border-y border-[var(--rule-hairline)] py-2.5 font-mono text-[11px] text-[var(--ink-secondary)]">
    <div className="flex flex-wrap items-center gap-x-4 gap-y-1">
      <span>{meshSummary}</span>
      <span className="text-[var(--ink-muted)]">|</span>
      <span>{solverSummary}</span>
    </div>
    <div className="flex flex-wrap items-center gap-2">
      {cadFile && (
        <a
          href={`https://github.com/ajeet-krish/FEA-studies/blob/main/cad/${cadFile}`}
          target="_blank"
          rel="noreferrer"
          className="inline-flex items-center gap-1 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2 py-0.5 text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
        >
          <Download className="h-3 w-3" />
          <span>{cadFile}</span>
        </a>
      )}
      <a
        href={`https://github.com/ajeet-krish/FEA-studies/blob/main/studies/${driverFile}`}
        target="_blank"
        rel="noreferrer"
        className="inline-flex items-center gap-1 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2 py-0.5 text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
      >
        <FileCode2 className="h-3 w-3" />
        <span>{driverFile}</span>
      </a>
      <button
        type="button"
        onClick={() => window.print()}
        className="inline-flex items-center gap-1 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2 py-0.5 text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
      >
        <Printer className="h-3 w-3" />
        <span>Print / PDF</span>
      </button>
    </div>
  </div>
);

export const MarginNote: React.FC<{
  label?: string;
  children: React.ReactNode;
}> = ({ label, children }) => (
  <aside className="my-3 border-l-2 border-[var(--rule-hairline)] pl-3 font-sans-ui text-xs leading-relaxed text-[var(--ink-muted)] xl:float-right xl:clear-right xl:-mr-56 xl:my-1 xl:w-48">
    {label && (
      <div className="mb-0.5 font-mono text-[10px] font-semibold uppercase tracking-wider text-[var(--accent-blueprint)]">
        {label}
      </div>
    )}
    <div>{children}</div>
  </aside>
);

export const ReportSection: React.FC<{
  id?: string;
  number: string;
  title: string;
  children: React.ReactNode;
}> = ({ id, number, title, children }) => (
  <section id={id} className="mx-auto max-w-[74ch] space-y-4 scroll-mt-20 pt-2">
    <h2 className="border-b border-[var(--rule-hairline)] pb-1.5 font-serif-body text-xl font-semibold tracking-tight text-[var(--ink-primary)]">
      <span className="mr-2 font-mono text-base text-[var(--accent-blueprint)]">{number}</span>
      {title}
    </h2>
    <div className="space-y-4">{children}</div>
  </section>
);

export const ReportSubsection: React.FC<{
  number: string;
  title: string;
  children: React.ReactNode;
}> = ({ number, title, children }) => (
  <div className="space-y-3 pt-2">
    <h3 className="font-serif-body text-base font-semibold text-[var(--ink-primary)]">
      <span className="mr-2 font-mono text-sm text-[var(--ink-muted)]">{number}</span>
      {title}
    </h3>
    <div className="space-y-3">{children}</div>
  </div>
);

export interface BooktabsColumn {
  key: string;
  header: string;
  align?: 'left' | 'right';
  mono?: boolean;
}

export const BooktabsTable: React.FC<{
  tableNumber: string;
  caption: string;
  columns: BooktabsColumn[];
  rows: Array<Record<string, React.ReactNode>>;
  wide?: boolean;
}> = ({ tableNumber, caption, columns, rows, wide = false }) => (
  <figure className={`my-6 ${wide ? 'mx-auto max-w-5xl' : 'mx-auto max-w-[74ch]'}`}>
    <figcaption className="mb-2 font-sans-ui text-xs text-[var(--ink-secondary)]">
      <span className="font-semibold text-[var(--ink-primary)]">{tableNumber}:</span> {caption}
    </figcaption>
    <div className="overflow-x-auto border-t-2 border-b-2 border-[var(--rule-strong)]">
      <table className="w-full border-collapse text-left">
        <thead>
          <tr className="border-b border-[var(--rule-strong)]/60 font-sans-ui text-[11px] font-semibold uppercase tracking-wider text-[var(--ink-primary)]">
            {columns.map((col) => (
              <th
                key={col.key}
                className={`px-3 py-2.5 ${col.align === 'right' ? 'text-right' : 'text-left'}`}
              >
                {col.header}
              </th>
            ))}
          </tr>
        </thead>
        <tbody className="divide-y divide-[var(--rule-hairline)]">
          {rows.map((row, idx) => (
            <tr key={idx} className="transition hover:bg-[var(--bg-tint)]/55">
              {columns.map((col) => (
                <td
                  key={col.key}
                  className={`px-3 py-2 text-xs ${
                    col.align === 'right' ? 'text-right' : 'text-left'
                  } ${
                    col.mono
                      ? 'font-mono tabular-nums text-[var(--ink-primary)]'
                      : 'font-sans-ui text-[var(--ink-secondary)]'
                  }`}
                >
                  {row[col.key]}
                </td>
              ))}
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  </figure>
);

export const StaticFigure: React.FC<{
  src: string;
  alt: string;
  figureNumber: string;
  caption: string;
}> = ({ src, alt, figureNumber, caption }) => {
  const [open, setOpen] = useState(false);

  useEffect(() => {
    if (!open) return;
    const onKey = (e: KeyboardEvent) => {
      if (e.key === 'Escape') setOpen(false);
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, [open]);

  return (
    <>
      <figure className="my-2">
        <div
          onClick={() => setOpen(true)}
          className="group relative cursor-zoom-in border border-[var(--rule-hairline)] bg-white p-2 transition hover:border-[var(--ink-primary)]"
        >
          <img src={src} alt={alt} className="w-full h-auto object-contain" loading="lazy" />
          <span className="pointer-events-none absolute right-2 top-2 inline-flex items-center gap-1 rounded-[2px] border border-[#D8D3C8] bg-[#F8F6F1]/90 px-1.5 py-0.5 font-mono text-[10px] text-[#141413] opacity-0 transition group-hover:opacity-100">
            <Maximize2 className="h-2.5 w-2.5" />
            <span>Zoom</span>
          </span>
        </div>
        <figcaption className="mt-2 font-sans-ui text-xs leading-relaxed text-[var(--ink-muted)]">
          <span className="font-semibold text-[var(--ink-primary)]">{figureNumber}:</span> {caption}
        </figcaption>
      </figure>

      {open && (
        <div
          className="fixed inset-0 z-50 flex items-center justify-center bg-black/75 p-4"
          onClick={() => setOpen(false)}
        >
          <div
            className="relative max-h-[92vh] max-w-5xl border border-[var(--rule-strong)] bg-white p-3"
            onClick={(e) => e.stopPropagation()}
          >
            <button
              type="button"
              onClick={() => setOpen(false)}
              aria-label="Close zoomed figure"
              className="absolute right-3 top-3 rounded-[2px] border border-[#D8D3C8] bg-[#F8F6F1] p-1.5 text-[#141413] hover:bg-[#141413] hover:text-[#F8F6F1]"
            >
              <X className="h-4 w-4" />
            </button>
            <img src={src} alt={alt} className="max-h-[80vh] w-auto object-contain mx-auto" />
            <div className="mt-2 border-t border-[#D8D3C8] pt-2 font-sans-ui text-xs text-[#3F3E3B]">
              <span className="font-semibold text-[#141413]">{figureNumber}:</span> {caption}
            </div>
          </div>
        </div>
      )}
    </>
  );
};

export const InteractivePlotFrame: React.FC<{
  figureNumber: string;
  caption: string;
  children: React.ReactNode;
}> = ({ figureNumber, caption, children }) => (
  <figure className="my-2">
    <div className="border border-[var(--rule-hairline)] bg-[var(--bg-plate)] p-3">{children}</div>
    <figcaption className="mt-2 font-sans-ui text-xs leading-relaxed text-[var(--ink-muted)]">
      <span className="font-semibold text-[var(--ink-primary)]">{figureNumber}:</span> {caption}
    </figcaption>
  </figure>
);

export const EditorialTabs: React.FC<{
  tabs: Array<{ key: string; label: string }>;
  activeKey: string;
  onChange: (key: string) => void;
}> = ({ tabs, activeKey, onChange }) => (
  <div className="mx-auto max-w-5xl border-b border-[var(--rule-hairline)]">
    <div className="flex flex-wrap gap-5">
      {tabs.map((t) => {
        const active = t.key === activeKey;
        return (
          <button
            key={t.key}
            type="button"
            onClick={() => onChange(t.key)}
            className={`relative pb-2.5 font-sans-ui text-xs font-medium transition active:translate-y-px ${
              active
                ? 'text-[var(--ink-primary)] font-semibold'
                : 'text-[var(--ink-muted)] hover:text-[var(--ink-primary)]'
            }`}
          >
            <span>{t.label}</span>
            {active && (
              <span className="absolute inset-x-0 -bottom-px h-0.5 bg-[var(--accent-blueprint)]" />
            )}
          </button>
        );
      })}
    </div>
  </div>
);
