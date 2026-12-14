import React from 'react';
import { CheckCircle2 } from 'lucide-react';

export interface KpiItem {
  label: string;
  value: string;
  detail?: string;
  accent?: 'primary' | 'amber' | 'emerald' | 'neutral';
}

export const KpiGrid: React.FC<{ items: KpiItem[]; cols?: 2 | 3 | 4 }> = ({ items, cols = 4 }) => {
  const gridCols =
    cols === 2
      ? 'grid-cols-1 sm:grid-cols-2'
      : cols === 3
      ? 'grid-cols-1 sm:grid-cols-3'
      : 'grid-cols-2 sm:grid-cols-4';

  const accentText = (accent?: KpiItem['accent']) => {
    if (accent === 'primary') return 'text-[var(--accent-primary)]';
    if (accent === 'amber') return 'text-[var(--accent-secondary)]';
    if (accent === 'emerald') return 'text-[var(--status-pass)]';
    return 'text-[var(--text-primary)]';
  };

  return (
    <div className={`grid ${gridCols} gap-3`}>
      {items.map((item) => (
        <div
          key={item.label}
          className="rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-3.5 py-3"
        >
          <div className="text-[11px] font-medium uppercase tracking-wider text-[var(--text-muted)]">
            {item.label}
          </div>
          <div className={`mt-1 font-mono text-lg font-semibold tabular-nums ${accentText(item.accent)}`}>
            {item.value}
          </div>
          {item.detail && (
            <div className="mt-0.5 text-xs text-[var(--text-secondary)]">{item.detail}</div>
          )}
        </div>
      ))}
    </div>
  );
};

export const StatusBadge: React.FC<{ label?: string; tone?: 'pass' | 'info' | 'amber' }> = ({
  label = 'PASS',
  tone = 'pass',
}) => {
  const styles =
    tone === 'pass'
      ? 'border-emerald-500/30 bg-emerald-500/10 text-emerald-700 dark:text-emerald-300'
      : tone === 'amber'
      ? 'border-amber-500/30 bg-amber-500/10 text-amber-700 dark:text-amber-300'
      : 'border-blue-500/30 bg-blue-500/10 text-blue-700 dark:text-blue-300';

  return (
    <span
      className={`inline-flex items-center gap-1 rounded-full border px-2 py-0.5 font-mono text-[11px] font-medium ${styles}`}
    >
      {tone === 'pass' && <CheckCircle2 className="h-3 w-3" />}
      {label}
    </span>
  );
};

export interface SpecTableColumn {
  key: string;
  header: string;
  align?: 'left' | 'right';
  mono?: boolean;
}

export const SpecTable: React.FC<{
  columns: SpecTableColumn[];
  rows: Array<Record<string, React.ReactNode>>;
  caption?: string;
}> = ({ columns, rows, caption }) => {
  return (
    <div className="overflow-hidden rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-surface)]">
      {caption && (
        <div className="border-b border-[var(--border-hairline)] bg-[var(--bg-subtle)]/50 px-3.5 py-2 text-xs font-semibold text-[var(--text-primary)]">
          {caption}
        </div>
      )}
      <div className="overflow-x-auto">
        <table className="w-full border-collapse text-left text-xs">
          <thead>
            <tr className="border-b border-[var(--border-hairline)] bg-[var(--bg-subtle)]/40 text-[11px] uppercase tracking-wider text-[var(--text-muted)]">
              {columns.map((col) => (
                <th
                  key={col.key}
                  className={`px-3.5 py-2 font-medium ${col.align === 'right' ? 'text-right' : 'text-left'}`}
                >
                  {col.header}
                </th>
              ))}
            </tr>
          </thead>
          <tbody className="divide-y divide-[var(--border-hairline)]">
            {rows.map((row, idx) => (
              <tr key={idx} className="transition hover:bg-[var(--bg-subtle)]/35">
                {columns.map((col) => (
                  <td
                    key={col.key}
                    className={`px-3.5 py-2 ${col.align === 'right' ? 'text-right' : 'text-left'} ${
                      col.mono ? 'font-mono tabular-nums text-[var(--text-primary)]' : 'text-[var(--text-secondary)]'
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
    </div>
  );
};

export const SectionCard: React.FC<{
  title: string;
  subtitle?: string;
  children: React.ReactNode;
}> = ({ title, subtitle, children }) => (
  <section className="space-y-3 rounded-xl border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-4 sm:p-5">
    <div>
      <h2 className="text-sm font-semibold tracking-tight text-[var(--text-primary)]">{title}</h2>
      {subtitle && <p className="mt-0.5 text-xs text-[var(--text-secondary)]">{subtitle}</p>}
    </div>
    {children}
  </section>
);
