import React, { useEffect, useMemo, useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { AnimatePresence, motion } from 'framer-motion';
import { ArrowRight, Search, X } from 'lucide-react';
import { NAV_ITEMS } from '../lib/navItems';

interface CommandPaletteProps {
  open: boolean;
  onClose: () => void;
}

export const CommandPalette: React.FC<CommandPaletteProps> = ({ open, onClose }) => {
  const [query, setQuery] = useState('');
  const [selectedIdx, setSelectedIdx] = useState(0);
  const navigate = useNavigate();

  const results = useMemo(() => {
    const q = query.trim().toLowerCase();
    if (!q) return NAV_ITEMS;
    return NAV_ITEMS.filter(
      (item) =>
        item.label.toLowerCase().includes(q) ||
        item.summary.toLowerCase().includes(q) ||
        item.keywords.toLowerCase().includes(q) ||
        item.chapter.includes(q)
    );
  }, [query]);

  useEffect(() => {
    setSelectedIdx(0);
    if (!open) setQuery('');
  }, [query, open]);

  useEffect(() => {
    if (!open) return;
    const onKeyDown = (e: KeyboardEvent) => {
      if (e.key === 'Escape') {
        onClose();
      } else if (e.key === 'ArrowDown') {
        e.preventDefault();
        setSelectedIdx((i) => (results.length > 0 ? (i + 1) % results.length : 0));
      } else if (e.key === 'ArrowUp') {
        e.preventDefault();
        setSelectedIdx((i) => (results.length > 0 ? (i - 1 + results.length) % results.length : 0));
      } else if (e.key === 'Enter' && results[selectedIdx]) {
        e.preventDefault();
        navigate(results[selectedIdx].path);
        onClose();
      }
    };
    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, [open, results, selectedIdx, navigate, onClose]);

  return (
    <AnimatePresence>
      {open && (
        <motion.div
          initial={{ opacity: 0 }}
          animate={{ opacity: 1 }}
          exit={{ opacity: 0 }}
          transition={{ duration: 0.14 }}
          className="fixed inset-0 z-50 flex items-start justify-center bg-black/50 p-4 pt-20"
          onClick={onClose}
        >
          <motion.div
            initial={{ opacity: 0, y: -6 }}
            animate={{ opacity: 1, y: 0 }}
            exit={{ opacity: 0, y: -6 }}
            transition={{ duration: 0.14, ease: 'easeOut' }}
            className="w-full max-w-xl border border-[var(--rule-strong)] bg-[var(--bg-canvas)] shadow-2xl"
            onClick={(e) => e.stopPropagation()}
          >
            <div className="flex items-center gap-2.5 border-b border-[var(--rule-hairline)] px-4 py-3">
              <Search className="h-4 w-4 text-[var(--ink-muted)]" />
              <input
                autoFocus
                type="text"
                value={query}
                onChange={(e) => setQuery(e.target.value)}
                placeholder="Search chapter, solver formulation, or benchmark..."
                className="w-full bg-transparent font-sans-ui text-sm text-[var(--ink-primary)] outline-none placeholder:text-[var(--ink-muted)]"
              />
              <button
                type="button"
                onClick={onClose}
                className="rounded-[2px] border border-[var(--rule-hairline)] p-1 text-[var(--ink-muted)] hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
              >
                <X className="h-3.5 w-3.5" />
              </button>
            </div>

            <div className="max-h-80 overflow-y-auto divide-y divide-[var(--rule-hairline)]">
              {results.length === 0 ? (
                <div className="px-4 py-8 text-center font-serif-body text-sm italic text-[var(--ink-muted)]">
                  No matching chapters or benchmarks found.
                </div>
              ) : (
                results.map((item, idx) => (
                  <button
                    key={item.path}
                    type="button"
                    onMouseEnter={() => setSelectedIdx(idx)}
                    onClick={() => {
                      navigate(item.path);
                      onClose();
                    }}
                    className={`flex w-full items-center justify-between px-4 py-2.5 text-left transition ${
                      idx === selectedIdx
                        ? 'bg-[var(--bg-tint)] text-[var(--ink-primary)]'
                        : 'text-[var(--ink-secondary)] hover:bg-[var(--bg-tint)]/50'
                    }`}
                  >
                    <div className="min-w-0 pr-3">
                      <div className="flex items-baseline gap-2.5">
                        <span className="font-mono text-xs text-[var(--accent-blueprint)]">
                          {item.chapter}
                        </span>
                        <span className="font-serif-body text-sm font-semibold text-[var(--ink-primary)]">
                          {item.label}
                        </span>
                      </div>
                      <div className="mt-0.5 truncate font-sans-ui text-xs text-[var(--ink-muted)]">
                        {item.summary}
                      </div>
                    </div>
                    <ArrowRight className="h-3.5 w-3.5 shrink-0 text-[var(--ink-muted)]" />
                  </button>
                ))
              )}
            </div>

            <div className="flex items-center justify-between border-t border-[var(--rule-hairline)] bg-[var(--bg-tint)]/50 px-4 py-2 font-mono text-[11px] text-[var(--ink-muted)]">
              <span>Arrows navigate · Enter opens</span>
              <span>ESC closes</span>
            </div>
          </motion.div>
        </motion.div>
      )}
    </AnimatePresence>
  );
};
