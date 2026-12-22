# CrucibleFEA Design System (`DESIGN.md`)

**Brand**: `CrucibleFEA: Agent-First C++20 Finite Element Solver` (current product main; study pages are pinned to `crucible-fea` v1.0.0)
**Primary Website**: `https://ajeet-krish.github.io/FEA-studies/`
**Product Repository**: `https://github.com/ajeet-krish/crucible-fea`
**Studies Repository**: `https://github.com/ajeet-krish/FEA-studies`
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
- **Quiet Monograph Top Bar (`48px`)**: `Contents` button (slide-over table of contents drawer), `CrucibleFEA` wordmark, centered italic running chapter or section header, `Search (Cmd+K)`, `Solver Repo` primary button to the product repository, Light/Dark toggle.
- **Three Sections**: `Solver` (chapter 00 product guide home), `Case Studies` (section landing plus chapters 01 to 12), and `Validation` (section landing plus chapters 13 to 18). Landing entries are unnumbered; deep pages keep global chapter numbers.
- **Product Guide Layout**: The solver home may use a masthead CTA row, in-page section jump navigation, capability and verification booktabs tables, and hand-authored CSS or SVG pipeline schematics, all within the palette, typography, and exclusions below.
- **Technical Paper Flow**: Centered single-column prose (`max-w-[74ch]`) with wide breakout bands (`max-w-5xl`) for Drafting-Frame 3D/2D viewports and paired static Matplotlib + interactive Recharts figures.
- **Book-Style Pagination**: `Previous` and `Next` links at the bottom of every page, followed by a quiet repository provenance footer naming the solver repo, studies repo, study solver pin, and product reference.

## 4. Drafting-Frame CAD Instrument
- Sharp `1px` border (`rounded-none`), `8px` L-shaped coordinate crosshair tick marks in all 4 corners, zero heavy SaaS header bar.
- Unobstructed canvas with minimal top-right mechanical `rounded-[2px]` camera/PNG/fullscreen controls (`1px` border, inverted-ink hover).
- Slim bottom instrument ruler bar housing field tabs, colormap selector, deformation scale + Play/Pause, Mesh/Ghost toggles, 3D Clip plane axis + slider, and integrated scientific colorbar.

## 5. Hard Exclusions
- Zero stat highlight boxes / KPI tiles.
- Zero pill badges / status chips / eyebrow tags.
- Zero rounded text bubbles wrapping paragraphs.
- Zero em dashes, en dashes, double hyphens, or triple hyphens in prose, markdown, HTML, or UI copy.
