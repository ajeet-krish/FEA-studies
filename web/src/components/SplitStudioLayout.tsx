import React from 'react';
import { StatusBadge } from './ReportPrimitives';

interface SplitStudioLayoutProps {
  eyebrow: string;
  title: string;
  subtitle: string;
  badge?: string;
  headerExtra?: React.ReactNode;
  viewport: React.ReactNode;
  report: React.ReactNode;
}

export const SplitStudioLayout: React.FC<SplitStudioLayoutProps> = ({
  eyebrow,
  title,
  subtitle,
  badge = 'VERIFIED',
  headerExtra,
  viewport,
  report,
}) => {
  return (
    <div className="space-y-6">
      <header className="flex flex-col gap-3 border-b border-[var(--border-hairline)] pb-5">
        <div className="space-y-1.5">
          <div className="flex items-center gap-2">
            <span className="font-mono text-[11px] font-medium uppercase tracking-wider text-[var(--accent-primary)]">
              {eyebrow}
            </span>
            <StatusBadge label={badge} tone="pass" />
          </div>
          <h1 className="text-2xl font-semibold tracking-tight text-[var(--text-primary)] sm:text-3xl">
            {title}
          </h1>
          <p className="max-w-3xl text-sm leading-relaxed text-[var(--text-secondary)]">{subtitle}</p>
        </div>
        {headerExtra && <div className="pt-1">{headerExtra}</div>}
      </header>

      <div className="grid grid-cols-1 gap-6 lg:grid-cols-12 lg:items-start">
        <div className="min-w-0 lg:col-span-6 lg:sticky lg:top-20">{viewport}</div>
        <div className="min-w-0 space-y-5 lg:col-span-6">{report}</div>
      </div>
    </div>
  );
};
