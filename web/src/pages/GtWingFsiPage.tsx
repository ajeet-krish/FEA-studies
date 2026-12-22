import React, { useState } from 'react';
import { ArrowUpRight } from 'lucide-react';
import {
  BooktabsTable,
  MarginNote,
  MonographChapter,
  ReportSection,
  StaticFigure,
  StudyMetadataStrip,
  WideBand,
} from '../components/ReportPrimitives';

interface StructuralVariant {
  id: 'v1' | 'v2' | 'v3' | 'v4';
  code: string;
  label: string;
  config: string;
  img: string;
  massKg: string;
  tipMm: string;
  midMm: string;
  twistDeg: string;
  alNomMpa: string;
  alGlobalMpa: string;
  cfrpMpa: string;
  sf: string;
  loadConservation: string;
  takeaway: string;
}

const STRUCTURAL_VARIANTS: StructuralVariant[] = [
  {
    id: 'v1',
    code: 'V1',
    label: 'V1: Swept Baseline',
    config: '680 mm pylon stance, 260/230 mm chord, 8 deg AoA, 269.4 N downforce',
    img: './assets/gt_wing_fsi/gt_wing_split_hero_v1.png',
    massKg: '14.55 kg',
    tipMm: '0.60 mm',
    midMm: '0.42 mm',
    twistDeg: '-0.10 deg',
    alNomMpa: '5.86 MPa',
    alGlobalMpa: '19.75 MPa',
    cfrpMpa: '15.58 MPa',
    sf: '47.1',
    loadConservation: '1.97% downforce error',
    takeaway:
      'Cantilevered 360 mm outboard wingtips deflect 0.60 mm under 269.4 N track load, while bending concentrates cleanly in the concave 6061-T6 swan-neck throat arch.',
  },
  {
    id: 'v2',
    code: 'V2',
    label: 'V2: Straight Track',
    config: '680 mm pylon stance, 260/260 mm constant chord, 8 deg AoA, 271.9 N downforce',
    img: './assets/gt_wing_fsi/gt_wing_split_hero_v2.png',
    massKg: '15.43 kg',
    tipMm: '0.61 mm',
    midMm: '0.49 mm',
    twistDeg: '-0.11 deg',
    alNomMpa: '6.45 MPa',
    alGlobalMpa: '21.69 MPa',
    cfrpMpa: '17.06 MPa',
    sf: '42.8',
    loadConservation: '2.31% downforce error',
    takeaway:
      'Full 260 mm tip chord increases outboard bending moment and adds +0.88 kg mass, pushing nominal pylon arch stress up +10% (6.45 MPa) relative to V1.',
  },
  {
    id: 'v3',
    code: 'V3',
    label: 'V3: Wide Stance',
    config: '980 mm pylon stance, 260/230 mm chord, 8 deg AoA, 267.7 N downforce',
    img: './assets/gt_wing_fsi/gt_wing_split_hero_v3.png',
    massKg: '14.57 kg',
    tipMm: '0.38 mm',
    midMm: '0.45 mm',
    twistDeg: '-0.08 deg',
    alNomMpa: '4.88 MPa',
    alGlobalMpa: '16.42 MPa',
    cfrpMpa: '12.72 MPa',
    sf: '56.5',
    loadConservation: '2.10% downforce error',
    takeaway:
      'Shifting pylons outboard by 150 mm per side shortens the wingtip cantilever, cutting tip deflection by 36% (0.38 mm) and lowering pylon arch stress by 17% (SF = 56.5).',
  },
  {
    id: 'v4',
    code: 'V4',
    label: 'V4: High-Load Gurney',
    config: '680 mm pylon stance, 12 deg AoA + 12 mm Gurney, 340.4 N downforce',
    img: './assets/gt_wing_fsi/gt_wing_split_hero_v4.png',
    massKg: '14.60 kg',
    tipMm: '0.62 mm',
    midMm: '0.44 mm',
    twistDeg: '-0.10 deg',
    alNomMpa: '6.91 MPa',
    alGlobalMpa: '20.85 MPa',
    cfrpMpa: '14.44 MPa',
    sf: '40.0',
    loadConservation: '1.53% downforce error',
    takeaway:
      'Highest aero load (+26.4% downforce) remains well within the linear elastic envelope: tip deflection stays 0.62 mm (< 0.1% half-span) and Safety Factor stays 40.0.',
  },
];

export const GtWingFsiPage: React.FC = () => {
  const [selectedId, setSelectedId] = useState<StructuralVariant['id']>('v4');
  const active = STRUCTURAL_VARIANTS.find((v) => v.id === selectedId) ?? STRUCTURAL_VARIANTS[0];

  return (
    <MonographChapter
      chapterLabel="Chapter 12 · Coupled Multiphysics (One-Way FSI)"
      title="GT Swan-Neck Rear Wing: Coupled Structural Response"
      lead="How does an aerodynamic downforce load of 340 N at 200 km/h travel from a carbon-fiber wing element, through an eccentric curved aluminum swan-neck arch, down to four M8 trunk bolts? This chapter maps AK-Vortex 3D CFD surface pressures directly onto 2-material quadratic Tet10 meshes in CrucibleFEA."
    >
      <StudyMetadataStrip
        cadFile="gt_wing_v1_swept_baseline_half.msh"
        driverFile="main_gt_wing_fsi.cpp"
        meshSummary="26.3k-28.1k nodes | 13.5k-14.3k Tet10 | CFRP + 6061-T6"
        solverSummary="Eigen SimplicialLDLT | One-Way FSI + 1g Gravity"
      />

      <ReportSection number="12.1" title="Aero-Structural Load Path & Swan-Neck Mechanics">
        <MarginNote label="One-Way FSI Gate">
          One-way coupling is valid when peak wingtip deflection stays under 1-2% of half-span (7-14 mm) and torsional twist stays under 0.5 deg. All four variants pass at &lt;= 0.62 mm and &lt;= 0.11 deg.
        </MarginNote>
        <p>
          An inverted motorsport rear wing generates negative lift (downforce) by accelerating air beneath its curved
          lower suction surface. To keep that lower surface completely free of mounting wakes,{' '}
          <strong>swan-neck pylons</strong> arch forward over the wing leading edge and attach to a clevis bracket on
          the upper pressure surface.
        </p>
        <p>
          Structurally, that aerodynamic advantage creates an eccentric C-shaped cantilever: downward pressure and
          streamwise drag on the wing must turn around the forward swan-neck throat before descending through the
          lightweighted truss pockets into the Z = 0 trunk foot. Using{' '}
          <code className="text-xs">map_fsi_to_crucible.py</code>, time-averaged static pressures from AK-Vortex
          (scaled to 200 km/h, q_inf = 1,893.5 Pa) are mapped onto CrucibleFEA exterior T6 faces via normal-aligned
          inverse-distance weighting.
        </p>

        <div className="flex flex-col sm:flex-row sm:items-center justify-between gap-3 rounded-[2px] border border-[var(--accent-blueprint)]/40 bg-[var(--bg-plate)] p-4">
          <div>
            <div className="font-mono text-[11px] uppercase tracking-wider text-[var(--accent-blueprint)]">
              Companion CFD Chapter
            </div>
            <div className="mt-0.5 font-serif-body text-sm font-semibold text-[var(--ink-primary)]">
              AK-Vortex 3.0: Spoilers vs. Rear Wings, Velocity Slices &amp; 3D Turntable
            </div>
          </div>
          <a
            href="https://ajeet-krish.github.io/AK-Vortex/#/gt-wing-fsi"
            target="_blank"
            rel="noreferrer"
            className="inline-flex shrink-0 items-center gap-1.5 rounded-[2px] border border-[var(--accent-blueprint)] bg-[var(--accent-blueprint)] px-3 py-1.5 font-sans-ui text-xs font-medium text-white transition hover:opacity-90"
          >
            <span>Read Aero Study</span>
            <ArrowUpRight className="h-3.5 w-3.5" />
          </a>
        </div>
      </ReportSection>

      <ReportSection number="12.2" title="Interactive V1-V4 Structural Explorer">
        <p>
          Each half-span assembly (Y &gt;= 0 symmetry) is solved with two isotropic material domains: quasi-isotropic
          CFRP (E = 70 GPa, nu = 0.30, rho = 1,550 kg/m^3) for the wing and endplate, and 6061-T6 Aluminum (E = 69 GPa,
          nu = 0.33, rho = 2,700 kg/m^3, sigma_y = 276 MPa) for the pylon, clevis, and mounting foot.
        </p>

        <WideBand>
          <div className="rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] p-4 space-y-4">
            <div className="flex flex-wrap items-center justify-between gap-2 border-b border-[var(--rule-hairline)] pb-3">
              <div className="flex flex-wrap gap-2">
                {STRUCTURAL_VARIANTS.map((v) => {
                  const isActive = v.id === active.id;
                  return (
                    <button
                      key={v.id}
                      type="button"
                      onClick={() => setSelectedId(v.id)}
                      className={`rounded-[2px] border px-3 py-1.5 font-mono text-xs font-medium transition ${
                        isActive
                          ? 'border-[var(--accent-blueprint)] bg-[var(--accent-blueprint)] text-white'
                          : 'border-[var(--rule-hairline)] bg-[var(--bg-canvas)] text-[var(--ink-primary)] hover:border-[var(--ink-primary)]'
                      }`}
                    >
                      {v.label}
                    </button>
                  );
                })}
              </div>
              <span className="font-mono text-[11px] text-[var(--ink-muted)]">{active.config}</span>
            </div>

            <div className="grid grid-cols-2 gap-3 sm:grid-cols-4">
              <div className="rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-canvas)] p-3">
                <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
                  Peak Tip Deflection
                </div>
                <div className="mt-1 font-mono text-lg font-semibold text-[var(--ink-primary)]">{active.tipMm}</div>
                <div className="font-mono text-[11px] text-[var(--ink-secondary)]">Midspan: {active.midMm}</div>
              </div>
              <div className="rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-canvas)] p-3">
                <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
                  Wingtip Twist
                </div>
                <div className="mt-1 font-mono text-lg font-semibold text-[var(--ink-primary)]">
                  {active.twistDeg}
                </div>
                <div className="font-mono text-[11px] text-[var(--ink-secondary)]">{active.loadConservation}</div>
              </div>
              <div className="rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-canvas)] p-3">
                <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
                  Al Nominal Stress
                </div>
                <div className="mt-1 font-mono text-lg font-semibold text-[var(--ink-primary)]">
                  {active.alNomMpa}
                </div>
                <div className="font-mono text-[11px] text-[var(--ink-secondary)]">
                  Seam peak: {active.alGlobalMpa}
                </div>
              </div>
              <div className="rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-canvas)] p-3">
                <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
                  Yield Safety Factor
                </div>
                <div className="mt-1 font-mono text-lg font-semibold text-[var(--ink-primary)]">{active.sf}</div>
                <div className="font-mono text-[11px] text-[var(--ink-secondary)]">
                  Mass: {active.massKg} | CFRP: {active.cfrpMpa}
                </div>
              </div>
            </div>

            <div className="overflow-hidden rounded-[2px] border border-[var(--rule-hairline)] bg-[#0f172a]">
              <img
                src={active.img}
                alt={`${active.label} coupled CFD and FEA split-view`}
                className="w-full h-auto block"
              />
            </div>

            <p className="font-sans-ui text-xs leading-relaxed text-[var(--ink-secondary)]">
              <strong className="text-[var(--ink-primary)]">{active.code} Structural Takeaway:</strong>{' '}
              {active.takeaway}
            </p>
          </div>
        </WideBand>
      </ReportSection>

      <ReportSection number="12.3" title="Swan-Neck Arch Stress, Load Paths & Mesh Sensitivity">
        <p>
          Close-up stress contours on the 6061-T6 pylon hardware show peak bending stresses concentrated along the inner
          concave swan-neck throat arch and the clevis attachment zone, while the triangular truss pockets keep the main
          vertical web lightly loaded. Moving the pylons outboard from 680 mm (V1) to 980 mm (V3) cuts tip deflection
          from 0.60 mm to 0.38 mm (-36%) and nominal arch stress from 5.86 MPa to 4.88 MPa (-17%).
        </p>

        <StaticFigure
          src="./assets/gt_wing_fsi/gt_wing_pylon_stress_closeup.png"
          alt="Swan-neck pylon and truss pocket von Mises stress comparison across V1, V3, and V4"
          figureNumber="Figure 12.1"
          caption="Side-view von Mises stress contours (MPa) in the 6061-T6 pylon and clevis hardware comparing V1 (680 mm), V3 (980 mm wide stance), and V4 (12 deg AoA + 12 mm Gurney)."
        />

        <StaticFigure
          src="./assets/gt_wing_fsi/gt_wing_master_comparison.png"
          alt="Master 6-panel V1-V4 FSI comparison"
          figureNumber="Figure 12.2"
          caption="Full V1-V4 multiphysics comparison and V1 coarse-vs-fine mesh sensitivity (11.1k vs. 26.5k Tet10 nodes)."
        />

        <BooktabsTable
          wide
          tableNumber="Table 12.1"
          caption="CrucibleFEA Tet10 structural summary and FSI load conservation audit across V1-V4."
          columns={[
            { key: 'variant', header: 'Variant' },
            { key: 'mass', header: 'Mass (kg)', align: 'right', mono: true },
            { key: 'err', header: 'FSI Lz Err', align: 'right', mono: true },
            { key: 'tip', header: 'Tip (mm)', align: 'right', mono: true },
            { key: 'mid', header: 'Mid (mm)', align: 'right', mono: true },
            { key: 'twist', header: 'Twist (deg)', align: 'right', mono: true },
            { key: 'alnom', header: 'Al Nom (MPa)', align: 'right', mono: true },
            { key: 'sf', header: 'Yield SF', align: 'right', mono: true },
          ]}
          rows={[
            {
              variant: 'V1 Swept Baseline (Fine)',
              mass: '14.55',
              err: '1.97%',
              tip: '0.60',
              mid: '0.42',
              twist: '-0.10',
              alnom: '5.86',
              sf: '47.1',
            },
            {
              variant: 'V1 Coarse (Sensitivity)',
              mass: '14.50',
              err: '1.18%',
              tip: '0.74',
              mid: '0.50',
              twist: '-0.10',
              alnom: '5.16',
              sf: '53.5',
            },
            {
              variant: 'V2 Straight Track',
              mass: '15.43',
              err: '2.31%',
              tip: '0.61',
              mid: '0.49',
              twist: '-0.11',
              alnom: '6.45',
              sf: '42.8',
            },
            {
              variant: 'V3 Wide Stance',
              mass: '14.57',
              err: '2.10%',
              tip: '0.38',
              mid: '0.45',
              twist: '-0.08',
              alnom: '4.88',
              sf: '56.5',
            },
            {
              variant: 'V4 High-Load Gurney',
              mass: '14.60',
              err: '1.53%',
              tip: '0.62',
              mid: '0.44',
              twist: '-0.10',
              alnom: '6.91',
              sf: '40.0',
            },
          ]}
        />
      </ReportSection>

      <ReportSection number="12.4" title="Real-World Structural Design Implications">
        <ul className="list-disc pl-5 space-y-2 text-[var(--ink-secondary)]">
          <li>
            <strong>Wide-stance mounts for high-speed stability:</strong> Placing pylons at 980 mm (V3) balances
            midspan bending (0.45 mm) against wingtip cantilever deflection (0.38 mm), preventing outer-tip aeroelastic
            flutter without adding structural mass.
          </li>
          <li>
            <strong>Filleting re-entrant junctions:</strong> While nominal swan-neck arch stress stays low (4.88 to 6.91
            MPa), local corner stress at the unfilleted foot/clevis interface reaches 16.4 to 21.7 MPa. Production CNC
            machining should include 3 to 4 mm blend radii at every pylon-to-foot and clevis transition.
          </li>
          <li>
            <strong>Solid CFRP baseline vs. hollow prepreg layup:</strong> Modeling the mainplane as solid isotropic
            CFRP (14.6 kg total assembly) yields a stiff upper-bound baseline (SF &gt;= 40). Transitioning to a hollow
            2 mm carbon skin over a Rohacell foam core would cut wing mass by roughly 60 to 70% while keeping tip
            deflections well inside the linear regime.
          </li>
        </ul>
      </ReportSection>
    </MonographChapter>
  );
};
