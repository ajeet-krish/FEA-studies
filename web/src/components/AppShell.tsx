import React, { useEffect, useState } from 'react';
import { Link, useLocation } from 'react-router-dom';
import { AnimatePresence, motion } from 'framer-motion';
import { ArrowLeft, ArrowRight, BookOpen, Github, Moon, Search, Sun, X } from 'lucide-react';
import { NAV_GROUPS, NAV_ITEMS, navReference } from '../lib/navItems';
import { SITE_LINKS } from '../lib/siteLinks';
import { CommandPalette } from './CommandPalette';

export const AppShell: React.FC<{ children: React.ReactNode }> = ({ children }) => {
  const location = useLocation();
  const [drawerOpen, setDrawerOpen] = useState(false);
  const [paletteOpen, setPaletteOpen] = useState(false);
  const [dark, setDark] = useState<boolean>(() => {
    if (typeof window === 'undefined') return false;
    return localStorage.getItem('crucible-theme') === 'dark';
  });

  useEffect(() => {
    const root = document.documentElement;
    if (dark) {
      root.classList.add('dark');
      localStorage.setItem('crucible-theme', 'dark');
    } else {
      root.classList.remove('dark');
      localStorage.setItem('crucible-theme', 'light');
    }
  }, [dark]);

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') {
        e.preventDefault();
        setPaletteOpen((o) => !o);
      }
      if (e.key === 'Escape') {
        setDrawerOpen(false);
      }
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, []);

  useEffect(() => {
    setDrawerOpen(false);
    window.scrollTo({ top: 0 });
  }, [location.pathname]);

  const currentIndex = Math.max(
    0,
    NAV_ITEMS.findIndex((i) => i.path === location.pathname)
  );
  const currentNav = NAV_ITEMS[currentIndex] ?? NAV_ITEMS[0];
  const prevNav = currentIndex > 0 ? NAV_ITEMS[currentIndex - 1] : null;
  const nextNav = currentIndex < NAV_ITEMS.length - 1 ? NAV_ITEMS[currentIndex + 1] : null;

  return (
    <div className="min-h-screen flex flex-col bg-[var(--bg-canvas)] text-[var(--ink-primary)]">
      {/* Quiet Monograph Top Bar */}
      <header className="sticky top-0 z-30 h-12 border-b border-[var(--rule-hairline)] bg-[var(--bg-canvas)]/92 backdrop-blur-sm">
        <div className="mx-auto flex h-full max-w-6xl items-center justify-between px-4 sm:px-6">
          <div className="flex items-center gap-3 min-w-0">
            <button
              type="button"
              onClick={() => setDrawerOpen(true)}
              aria-label="Open chapter index"
              className="inline-flex items-center gap-1.5 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2.5 py-1 font-sans-ui text-xs font-medium text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)] active:translate-y-px"
            >
              <BookOpen className="h-3.5 w-3.5" />
              <span>Contents</span>
            </button>

            <Link
              to="/"
              className="font-serif-body text-sm font-semibold tracking-tight text-[var(--ink-primary)] hover:text-[var(--accent-blueprint)]"
            >
              CrucibleFEA
            </Link>
          </div>

          {/* Center running chapter header (printed monograph style) */}
          <div className="hidden md:flex items-center gap-2 truncate px-4">
            <span className="font-mono text-[11px] text-[var(--ink-muted)]">
              {currentNav.kind === 'section' ? currentNav.chapter : `CH. ${currentNav.chapter}`}
            </span>
            <span className="font-serif-body italic text-xs text-[var(--ink-secondary)] truncate">
              {currentNav.label}
            </span>
          </div>

          <div className="flex items-center gap-2">
            <button
              type="button"
              onClick={() => setPaletteOpen(true)}
              className="inline-flex items-center gap-2 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2.5 py-1 font-sans-ui text-xs text-[var(--ink-secondary)] transition hover:border-[var(--ink-primary)] hover:text-[var(--ink-primary)] active:translate-y-px"
            >
              <Search className="h-3 w-3" />
              <span className="hidden sm:inline">Search</span>
              <kbd className="font-mono text-[10px] text-[var(--ink-muted)]">⌘K</kbd>
            </button>

            <a
              href={SITE_LINKS.productRepo}
              target="_blank"
              rel="noreferrer"
              aria-label="Open the CrucibleFEA solver repository"
              className="inline-flex items-center gap-1.5 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2.5 py-1 font-sans-ui text-xs font-medium text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)] active:translate-y-px"
            >
              <Github className="h-3.5 w-3.5" />
              <span className="hidden sm:inline">Solver Repo</span>
            </a>

            <button
              type="button"
              onClick={() => setDark((d) => !d)}
              aria-label="Toggle theme"
              className="inline-flex items-center justify-center rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] p-1.5 text-[var(--ink-secondary)] transition hover:border-[var(--ink-primary)] hover:text-[var(--ink-primary)] active:translate-y-px"
            >
              {dark ? <Sun className="h-3.5 w-3.5" /> : <Moon className="h-3.5 w-3.5" />}
            </button>
          </div>
        </div>
      </header>

      {/* Slide-over Chapter Index Drawer */}
      <AnimatePresence>
        {drawerOpen && (
          <motion.div
            initial={{ opacity: 0 }}
            animate={{ opacity: 1 }}
            exit={{ opacity: 0 }}
            transition={{ duration: 0.15 }}
            className="fixed inset-0 z-50 flex bg-black/45"
            onClick={() => setDrawerOpen(false)}
          >
            <motion.aside
              initial={{ x: -280 }}
              animate={{ x: 0 }}
              exit={{ x: -280 }}
              transition={{ duration: 0.18, ease: 'easeOut' }}
              className="flex h-full w-80 max-w-[85vw] flex-col border-r border-[var(--rule-hairline)] bg-[var(--bg-canvas)] p-5 overflow-y-auto"
              onClick={(e) => e.stopPropagation()}
            >
              <div className="flex items-center justify-between border-b border-[var(--rule-strong)] pb-3">
                <div>
                  <div className="font-mono text-[10px] uppercase tracking-widest text-[var(--ink-muted)]">
                    Table of Contents
                  </div>
                  <div className="font-serif-body text-base font-semibold text-[var(--ink-primary)]">
                    CrucibleFEA Monograph
                  </div>
                </div>
                <button
                  type="button"
                  onClick={() => setDrawerOpen(false)}
                  aria-label="Close chapter index"
                  className="rounded-[2px] border border-[var(--rule-hairline)] p-1 text-[var(--ink-secondary)] hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
                >
                  <X className="h-4 w-4" />
                </button>
              </div>

              <nav className="mt-5 space-y-6">
                {NAV_GROUPS.map((group) => {
                  const items = NAV_ITEMS.filter((i) => i.group === group);
                  return (
                    <div key={group} className="space-y-1.5">
                      <div className="border-b border-[var(--rule-hairline)] pb-1 font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
                        {group}
                      </div>
                      <ul className="space-y-1">
                        {items.map((item) => {
                          const active = location.pathname === item.path;
                          return (
                            <li key={item.path}>
                              <Link
                                to={item.path}
                                className={`flex items-baseline gap-2.5 py-1.5 px-2 text-xs transition ${
                                  active
                                    ? 'border-l-2 border-[var(--accent-blueprint)] bg-[var(--bg-tint)] font-semibold text-[var(--ink-primary)]'
                                    : 'text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] hover:bg-[var(--bg-tint)]/60'
                                }`}
                              >
                                <span className="font-mono text-[11px] text-[var(--ink-muted)]">
                                  {item.chapter}
                                </span>
                                <span className="font-serif-body text-sm">{item.label}</span>
                              </Link>
                            </li>
                          );
                        })}
                      </ul>
                    </div>
                  );
                })}
              </nav>
            </motion.aside>
          </motion.div>
        )}
      </AnimatePresence>

      {/* Main Paper Body */}
      <main className="mx-auto w-full max-w-5xl flex-1 px-4 py-8 sm:px-6 lg:py-12">{children}</main>

      {/* Book-Style Chapter Pagination Footer */}
      <footer className="mx-auto w-full max-w-5xl px-4 pb-12 sm:px-6">
        <div className="grid grid-cols-1 gap-4 border-t border-[var(--rule-strong)] pt-6 sm:grid-cols-2">
          <div>
            {prevNav && (
              <Link
                to={prevNav.path}
                className="group inline-flex flex-col gap-0.5 text-left"
              >
                <span className="inline-flex items-center gap-1 font-mono text-[11px] uppercase tracking-wider text-[var(--ink-muted)] group-hover:text-[var(--accent-blueprint)]">
                  <ArrowLeft className="h-3 w-3" />
                  <span>Previous</span>
                </span>
                <span className="font-serif-body text-sm font-medium text-[var(--ink-primary)] group-hover:underline">
                  {navReference(prevNav)}
                </span>
              </Link>
            )}
          </div>
          <div className="sm:text-right">
            {nextNav && (
              <Link
                to={nextNav.path}
                className="group inline-flex flex-col gap-0.5 sm:items-end"
              >
                <span className="inline-flex items-center gap-1 font-mono text-[11px] uppercase tracking-wider text-[var(--ink-muted)] group-hover:text-[var(--accent-blueprint)]">
                  <span>Next</span>
                  <ArrowRight className="h-3 w-3" />
                </span>
                <span className="font-serif-body text-sm font-medium text-[var(--ink-primary)] group-hover:underline">
                  {navReference(nextNav)}
                </span>
              </Link>
            )}
          </div>
        </div>

        <div className="mt-8 flex flex-col gap-2 border-t border-[var(--rule-hairline)] pt-4 font-mono text-[11px] text-[var(--ink-muted)] sm:flex-row sm:items-center sm:justify-between">
          <div className="flex flex-wrap items-center gap-x-3 gap-y-1">
            <a
              href={SITE_LINKS.productRepo}
              target="_blank"
              rel="noreferrer"
              className="hover:text-[var(--accent-blueprint)] hover:underline"
            >
              CrucibleFEA solver repository
            </a>
            <span aria-hidden="true">·</span>
            <a
              href={SITE_LINKS.studiesRepo}
              target="_blank"
              rel="noreferrer"
              className="hover:text-[var(--accent-blueprint)] hover:underline"
            >
              FEA-studies source repository
            </a>
          </div>
          <div>
            Study solver pin: {SITE_LINKS.solverTagPinned} · Product reference:{' '}
            {SITE_LINKS.productReferenceLabel}
          </div>
        </div>
      </footer>

      <CommandPalette open={paletteOpen} onClose={() => setPaletteOpen(false)} />
    </div>
  );
};
