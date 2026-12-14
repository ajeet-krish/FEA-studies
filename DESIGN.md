# CrucibleFEA Design System (`DESIGN.md`)

**Brand**: `CrucibleFEA: C++ 2D/3D Structural, Thermal, & Modal Finite Element Solver`
**Repository**: `https://github.com/ajeet-krish/Cauchy-FEA`
**Aesthetic Direction**: Aerospace Technical Monograph (editorial clarity inspired by Stripe Docs and Distill.pub, paired with hairline grid precision inspired by Linear).

## 1. Color System

### Light Mode (Default)
- Canvas background: `#FAF9F7` (warm-white paper)
- Elevated surface: `#FFFFFF`
- Subtle surface / table header: `#F1F5F9`
- Primary ink: `#0F172A`
- Secondary ink: `#475569`
- Muted / caption ink: `#64748B`
- Hairline border: `#E2E8F0` (`1px`)
- Primary accent (Precision Cobalt): `#1D4ED8` (hover `#1E40AF`)
- Secondary accent (Thermal Amber): `#D97706`
- Pass / Verified Emerald: `#059669`
- Warning / Error Red: `#DC2626`

### Dark Mode (Toggle)
- Canvas background: `#0B0F17` (deep slate-obsidian)
- Elevated surface: `#111827`
- Subtle surface / table header: `#1E293B`
- Primary ink: `#F8FAFC`
- Secondary ink: `#94A3B8`
- Muted / caption ink: `#64748B`
- Hairline border: `rgba(255, 255, 255, 0.10)` (`1px`)
- Primary accent (Cobalt): `#60A5FA`
- Secondary accent (Thermal Amber): `#FBBF24`
- Pass / Verified Emerald: `#34D399`
- Warning / Error Red: `#F87171`

### Scientific Colormaps (Strict)
Only perceptually uniform / diverging scientific colormaps are permitted in WebGL viewports and plots:
- `turbo` (default for stress / displacement magnitude)
- `viridis` (perceptually uniform, colorblind-safe)
- `coolwarm` (diverging, ideal for temperature / signed stress)
Rainbow / `jet` colormaps are strictly excluded.

## 2. Typography
- **UI & Engineering Prose**: `Inter`, system sans-serif fallback.
- **Data, KPIs, Tables, Badges, Code**: `JetBrains Mono` with `font-variant-numeric: tabular-nums`.
- **Mathematical Formulations**: `KaTeX`.

## 3. Layout & Navigation Architecture
- **Global Chrome**:
  - Persistent collapsible left sidebar rail grouped into:
    1. Overview
    2. Flagship 3D (`Lug Bracket`, `Rocket Chamber`)
    3. Multiphysics (`Modal`, `Nonlinear`, `Contact`)
    4. Bending & Thermal (`Bending & Adaptivity`, `Thermal V&V Suite`)
    5. Verification & Theory (`V&V Matrix, Scaling & Theory`)
  - Slim top utility bar (`56px`): sidebar toggle, breadcrumb, `Cmd+K` command palette trigger, GitHub link, Light/Dark theme toggle.
- **Case Pages (Split-Studio)**:
  - Desktop (`lg:` and above): sticky interactive Three.js 2D/3D viewport on one column paired with scrollable engineering report (KPIs, equations, spec tables, validation charts) on the other.
  - Mobile: clean vertical stack with full-width interactive viewport above the report.

## 4. Interactive Three.js 2D/3D Viewport Controls
- Field switcher (`Von Mises`, `Displacement`, `Temperature`, `Sigma xx`, `Sigma yy`, `Sigma 1`, plus `Mode 1/2/3` for modal).
- Colormap selector (`Turbo`, `Viridis`, `Coolwarm`) + live formatted min/mid/max colorbar with physical units.
- Deformation scale slider + Play/Pause sinusoidal load-cycle animation.
- Wireframe overlay toggle + Undeformed ghost mesh toggle.
- 3D Clip/Section plane control (`Off`, `X`, `Y`, `Z` axis + normalized offset slider).
- Camera view presets (`Iso`, `Front`, `Top`, `Side`, `Reset`), fullscreen expand, and high-res PNG export.
- Raycast hover probe tooltip showing cursor `(x, y, z)` coordinates and exact interpolated field value.

## 5. Surfaces, Motion & Hard Exclusions
- `1px` hairline structural borders, subtle elevation on floating HUD toolbars, segmented pill controls, `active:scale-[0.98]` press states.
- Snappy transitions (`150ms` to `250ms` ease-out / spring), sliding tab indicators, `Cmd+K` dialog, zero scroll-jacking.
- **Hard Exclusions**: No glowing neon gradients, no marketing fluff, no stock photos, no placeholder metrics, no em/en dashes or double/triple hyphens in UI copy.
