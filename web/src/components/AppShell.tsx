import React, { useEffect, useState } from 'react';
import { Link, useLocation } from 'react-router-dom';
import {
  Activity,
  Box,
  ChevronLeft,
  ChevronRight,
  Flame,
  Github,
  Layers,
  Menu,
  Moon,
  Search,
  ShieldCheck,
  Sun,
  X,
} from 'lucide-react';
import { NAV_ITEMS, NavEntry } from '../lib/navItems';
import { CommandPalette } from './CommandPalette';

const GROUPS: NavEntry['group'][] = [
  'Overview',
  'Flagship 3D',
  'Multiphysics',
  'Bending & Thermal',
  'Verification & Theory',
];

function groupIcon(group: NavEntry['group']) {
  if (group === 'Flagship 3D') return <Box className="h-3.5 w-3.5" />;
  if (group === 'Multiphysics') return <Activity className="h-3.5 w-3.5" />;
  if (group === 'Bending & Thermal') return <Flame className="h-3.5 w-3.5" />;
  if (group === 'Verification & Theory') return <ShieldCheck className="h-3.5 w-3.5" />;
  return <Layers className="h-3.5 w-3.5" />;
}

export const AppShell: React.FC<{ children: React.ReactNode }> = ({ children }) => {
  const location = useLocation();
  const [collapsed, setCollapsed] = useState(false);
  const [mobileOpen, setMobileOpen] = useState(false);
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
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, []);

  useEffect(() => {
    setMobileOpen(false);
    window.scrollTo({ top: 0 });
  }, [location.pathname]);

  const currentNav = NAV_ITEMS.find((i) => i.path === location.pathname) ?? NAV_ITEMS[0];

  const SidebarContent = (
    <div className="flex h-full flex-col justify-between py-4">
      <div className="space-y-5 px-3">
        <Link to="/" className="flex items-center gap-2.5 px-2">
          <div className="flex h-7 w-7 shrink-0 items-center justify-center rounded-md bg-[var(--accent-primary)] font-mono text-xs font-bold text-white">
            CF
          </div>
          {!collapsed && (
            <div className="min-w-0">
              <div className="truncate text-sm font-semibold tracking-tight text-[var(--text-primary)]">
                CrucibleFEA
              </div>
              <div className="truncate font-mono text-[10px] text-[var(--text-muted)]">
                C++20 Structural &amp; Thermal
              </div>
            </div>
          )}
        </Link>

        <nav className="space-y-4">
          {GROUPS.map((group) => {
            const items = NAV_ITEMS.filter((i) => i.group === group);
            return (
              <div key={group} className="space-y-1">
                {!collapsed && (
                  <div className="flex items-center gap-1.5 px-2 text-[10px] font-semibold uppercase tracking-wider text-[var(--text-muted)]">
                    {groupIcon(group)}
                    <span>{group}</span>
                  </div>
                )}
                {items.map((item) => {
                  const active = location.pathname === item.path;
                  return (
                    <Link
                      key={item.path}
                      to={item.path}
                      title={collapsed ? item.label : undefined}
                      className={`flex items-center gap-2 rounded-lg px-2.5 py-1.5 text-xs font-medium transition active:scale-[0.98] ${
                        active
                          ? 'bg-[var(--accent-primary)]/12 text-[var(--accent-primary)] font-semibold'
                          : 'text-[var(--text-secondary)] hover:bg-[var(--bg-subtle)] hover:text-[var(--text-primary)]'
                      }`}
                    >
                      {collapsed ? (
                        <span className="mx-auto font-mono text-[11px]">{item.label.slice(0, 2)}</span>
                      ) : (
                        <span className="truncate">{item.label}</span>
                      )}
                    </Link>
                  );
                })}
              </div>
            );
          })}
        </nav>
      </div>

      {!collapsed && (
        <div className="px-4 pt-4 border-t border-[var(--border-hairline)]">
          <div className="font-mono text-[10px] text-[var(--text-muted)]">74 / 74 GTests Passing</div>
          <div className="mt-0.5 font-mono text-[10px] text-[var(--status-pass)]">
            V&amp;V Suite · C++20 + OpenMP
          </div>
        </div>
      )}
    </div>
  );

  return (
    <div className="min-h-screen flex bg-[var(--bg-canvas)] text-[var(--text-primary)]">
      {/* Desktop Left Rail */}
      <aside
        className={`hidden lg:flex flex-col shrink-0 border-r border-[var(--border-hairline)] bg-[var(--bg-surface)] sticky top-0 h-screen transition-all duration-200 ${
          collapsed ? 'w-16' : 'w-60'
        }`}
      >
        {SidebarContent}
      </aside>

      {/* Mobile Drawer */}
      {mobileOpen && (
        <div className="fixed inset-0 z-50 flex lg:hidden">
          <div className="fixed inset-0 bg-black/45" onClick={() => setMobileOpen(false)} />
          <aside className="relative z-10 w-64 border-r border-[var(--border-hairline)] bg-[var(--bg-surface)]">
            <button
              type="button"
              onClick={() => setMobileOpen(false)}
              className="absolute right-3 top-3 rounded p-1 text-[var(--text-muted)] hover:bg-[var(--bg-subtle)]"
            >
              <X className="h-4 w-4" />
            </button>
            {SidebarContent}
          </aside>
        </div>
      )}

      {/* Main Content Area */}
      <div className="flex min-w-0 flex-1 flex-col">
        {/* Slim Top Utility Bar */}
        <header className="sticky top-0 z-30 flex h-14 items-center justify-between border-b border-[var(--border-hairline)] bg-[var(--bg-surface)]/85 px-4 backdrop-blur-md sm:px-6">
          <div className="flex items-center gap-2.5 min-w-0">
            <button
              type="button"
              onClick={() => setMobileOpen(true)}
              className="rounded-md border border-[var(--border-hairline)] p-1.5 text-[var(--text-secondary)] lg:hidden"
              aria-label="Open navigation"
            >
              <Menu className="h-4 w-4" />
            </button>
            <button
              type="button"
              onClick={() => setCollapsed((c) => !c)}
              className="hidden lg:inline-flex rounded-md border border-[var(--border-hairline)] p-1.5 text-[var(--text-secondary)] hover:text-[var(--text-primary)]"
              aria-label="Toggle sidebar"
            >
              {collapsed ? <ChevronRight className="h-3.5 w-3.5" /> : <ChevronLeft className="h-3.5 w-3.5" />}
            </button>
            <div className="flex items-center gap-1.5 truncate text-xs text-[var(--text-muted)]">
              <span className="hidden sm:inline font-mono">{currentNav.group}</span>
              <span className="hidden sm:inline">/</span>
              <span className="truncate font-medium text-[var(--text-primary)]">{currentNav.label}</span>
            </div>
          </div>

          <div className="flex items-center gap-2">
            <button
              type="button"
              onClick={() => setPaletteOpen(true)}
              className="flex items-center gap-2 rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-canvas)] px-2.5 py-1.5 text-xs text-[var(--text-secondary)] transition hover:border-[var(--accent-primary)]/40 hover:text-[var(--text-primary)] active:scale-[0.98]"
            >
              <Search className="h-3.5 w-3.5" />
              <span className="hidden sm:inline">Quick jump</span>
              <kbd className="rounded border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-1.5 py-0.5 font-mono text-[10px]">
                ⌘K
              </kbd>
            </button>

            <a
              href="https://github.com/ajeet-krish/Cauchy-FEA"
              target="_blank"
              rel="noreferrer"
              className="inline-flex items-center gap-1.5 rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-2.5 py-1.5 text-xs font-medium text-[var(--text-primary)] transition hover:bg-[var(--bg-subtle)] active:scale-[0.98]"
            >
              <Github className="h-3.5 w-3.5" />
              <span className="hidden sm:inline">GitHub</span>
            </a>

            <button
              type="button"
              onClick={() => setDark((d) => !d)}
              aria-label="Toggle theme"
              className="rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-1.5 text-[var(--text-secondary)] transition hover:text-[var(--text-primary)] active:scale-[0.98]"
            >
              {dark ? <Sun className="h-4 w-4 text-amber-400" /> : <Moon className="h-4 w-4" />}
            </button>
          </div>
        </header>

        <main className="mx-auto w-full max-w-7xl flex-1 px-4 py-6 sm:px-6 lg:px-8">{children}</main>
      </div>

      <CommandPalette open={paletteOpen} onClose={() => setPaletteOpen(false)} />
    </div>
  );
};
