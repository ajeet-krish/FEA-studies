# CrucibleFEA Design System (`DESIGN.md`)

**Brand**: `CrucibleFEA: C++ 2D/3D Structural, Thermal, & Modal Finite Element Solver`
**Repository**: `https://github.com/ajeet-krish/Crucible-FEA`
**Aesthetic Direction**: Technical Paper & Margin Instrument (Archival engineering monograph inspired by LaTeX/ASME publications, Tufte, and Distill.pub, with zero SaaS stat boxes or badge pills).

## 1. Color System (Archival Paper & Blueprint Ink)

### Light Mode (Default)
- Canvas background: `#F8F6F1` (warm archival cream paper)
- Elevated / figure plate: `#FFFFFF`
- Subtle tint: `#EFECE4`
- Primary ink: `#141413` (carbon ink)
- Secondary ink: `#3F3E3B`
- Muted / caption ink: `#6E6C66`
- Hairline rule: `#D8D3C8` (`1px`)
- Strong booktabs rule: `#141413` (`2px` top/bottom rules)
- Primary accent (Prussian Blueprint Blue): `#1B4965`
- Secondary figure accent (Vermilion): `#B83A2D`

### Dark Mode (Toggle)
- Canvas background: `#121316` (warm charcoal-ink)
- Elevated / figure plate: `#181A1F`
- Subtle tint: `#1F2229`
- Primary ink: `#EAE6DF` (parchment text)
- Secondary ink: `#B3AEA5`
- Muted / caption ink: `#837E75`
- Hairline rule: `rgba(234, 230, 223, 0.14)` (`1px`)
- Strong booktabs rule: `#EAE6DF`
- Primary accent (Blueprint Blue): `#6EA8C8`
- Secondary figure accent (Vermilion): `#E06D5E`

### Scientific Colormaps (Strict)
Only perceptually uniform / diverging scientific colormaps are permitted in WebGL viewports and plots:
- `turbo` (default for stress / displacement magnitude)
- `viridis` (perceptually uniform, colorblind-safe)
- `coolwarm` (diverging, ideal for temperature / signed stress)
Rainbow / `jet` colormaps are strictly excluded.

## 2. Typography
- **Body Prose & Numbered Headings**: `Source Serif 4`, Georgia, serif (`line-height: 1.72`, `max-width: 74ch`).
- **UI Controls, Running Header, Captions**: `IBM Plex Sans`.
- **Tables, Equations Metadata, CAD Readouts**: `IBM Plex Mono` with `font-variant-numeric: tabular-nums`.
- **Mathematical Formulations**: `KaTeX` (unboxed, directly on paper).

## 3. Layout & Navigation Architecture
- **Quiet Monograph Top Bar (`48px`)**: `Index` button (slide-over Chapter Index drawer), `CrucibleFEA` wordmark, centered italic running chapter header, `Search (Cmd+K)`, `GitHub`, Light/Dark toggle.
- **Technical Paper Flow**: Centered single-column prose (`max-w-[74ch]`) with wide breakout bands (`max-w-5xl`) for Drafting-Frame 3D/2D viewports and paired static Matplotlib + interactive Recharts figures.
- **Book-Style Pagination**: `Previous Chapter` and `Next Chapter` links at the bottom of every chapter.

## 4. Drafting-Frame CAD Instrument
- Sharp `1px` border (`rounded-none`), `8px` L-shaped coordinate crosshair tick marks in all 4 corners, zero heavy SaaS header bar.
- Unobstructed canvas with minimal top-right mechanical `rounded-[2px]` camera/PNG/fullscreen controls (`1px` border, inverted-ink hover).
- Slim bottom instrument ruler bar housing field tabs, colormap selector, deformation scale + Play/Pause, Mesh/Ghost toggles, 3D Clip plane axis + slider, and integrated scientific colorbar.

## 5. Hard Exclusions
- Zero stat highlight boxes / KPI tiles.
- Zero pill badges / status chips / eyebrow tags.
- Zero rounded text bubbles wrapping paragraphs.
- Zero em dashes, en dashes, double hyphens, or triple hyphens in prose, markdown, HTML, or UI copy.
