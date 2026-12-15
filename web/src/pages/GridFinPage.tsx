import React, { useState } from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  MarginNote,
  MonographChapter,
  ReportSection,
  StaticFigure,
  StudyMetadataStrip,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

export const GridFinPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.grid_fin;
  const [activeMode, setActiveMode] = useState<number | undefined>(undefined);

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '90,717';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '30,239';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '15,053';
  const tMin = meta?.T_min_k ? `${Number(meta.T_min_k).toFixed(0)} K` : '320 K';
  const tMax = meta?.T_max_k ? `${Number(meta.T_max_k).toFixed(0)} K` : '898 K';
  const maxDisp = meta?.max_disp_mm ? `${Number(meta.max_disp_mm).toFixed(2)} mm` : '2.64 mm';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '182.1 MPa';
  const fos = meta?.fos ? Number(meta.fos).toFixed(2) : '4.83';
  const freqs = Array.isArray(meta?.frequencies_hz)
    ? (meta.frequencies_hz as number[])
    : [198.37, 235.84, 505.01, 651.02];

  const modeButtons: Array<{ label: string; idx: number | undefined }> = [
    { label: 'Reentry Aero-Heating', idx: undefined },
    { label: `Mode 1 (${freqs[0].toFixed(0)} Hz)`, idx: 0 },
    { label: `Mode 2 (${freqs[1].toFixed(0)} Hz)`, idx: 1 },
    { label: `Mode 3 (${freqs[2].toFixed(0)} Hz)`, idx: 2 },
    { label: `Mode 4 (${freqs[3].toFixed(0)} Hz)`, idx: 3 },
  ];

  return (
    <MonographChapter
      chapterLabel="Chapter 07 · Case Study 7"
      title="Hypersonic Titanium Grid Fin"
      lead="How does a reusable rocket steer itself back through the atmosphere at Mach 4 without melting or snapping off? This 3D simulation tests a Falcon-style titanium waffle fin under glowing reentry heat, supersonic air drag, and natural vibration."
    >
      <StudyMetadataStrip
        cadFile="grid_fin.step"
        driverFile="main_grid_fin.cpp"
        meshSummary="3D T10 Ti-6Al-4V"
        solverSummary="3D Aero-Thermal + Modal"
      />
      <ReportSection number="7.1" title="Why Reusable Boosters Use Waffle-Grid Fins">
        <MarginNote label="Flutter Margin">
          898 K leading-edge reentry heating + supersonic drag; first flap mode (198.4 Hz) clears 120 Hz booster buffet.
        </MarginNote>
        <p>
          When a rocket booster falls back to Earth at four times the speed of sound, its steering fins face a brutal
          combination of scorching air friction on the leading edges and heavy aerodynamic drag inside the open cells.
          Machined from solid titanium (Ti-6Al-4V), the waffle lattice packs huge stiffness into a compact folding frame.
        </p>
        <p>
          CrucibleFEA models the 45-degree diagonal waffle lattice, tapered root shoulders, and hinged actuator yoke (
          <code className="text-xs">grid_fin.step</code>, {nodes} nodes, {elems} curved blocks, {dofs} unknowns),
          clamping the drive shaft root while exposing the leading edges to 1,150 K Mach 4 stagnation air and radiative
          cooling to the upper atmosphere.
        </p>
      </ReportSection>

      <WideBand>
        <div className="mb-3 flex flex-wrap items-center gap-2">
          <span className="font-mono text-xs uppercase tracking-wider text-[var(--ink-muted)]">
            View Mode:
          </span>
          {modeButtons.map((btn) => {
            const active = activeMode === btn.idx;
            return (
              <button
                key={btn.label}
                type="button"
                onClick={() => setActiveMode(btn.idx)}
                className={`rounded border px-2.5 py-1 font-mono text-xs transition-colors ${
                  active
                    ? 'border-[var(--accent-blueprint)] bg-[var(--accent-blueprint)] text-white'
                    : 'border-[var(--rule-hairline)] bg-[var(--bg-plate)] text-[var(--ink-primary)] hover:border-[var(--ink-muted)]'
                }`}
              >
                {btn.label}
              </button>
            );
          })}
        </div>
        <FeaViewport
          datasetFile="grid_fin.json"
          figureNumber="Figure 7.1"
          caption={`Interactive 3D titanium grid fin. Inspect the ${tMax} glowing leading edges, switch to Stress, or click Mode 1 to 4 above to animate 3D vibration shapes.`}
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
          externalModeIndex={activeMode}
        />
      </WideBand>

      <ReportSection number="7.2" title="Aero-Heating, Drag & Vibration Checks">
        <p>
          CrucibleFEA first solves combined convective air heating and infrared surface radiation to find the
          temperature map, then couples thermal expansion with 85 kPa leading-edge pressure and 18 kPa internal cell
          shear drag, and finally extracts the first four 3D vibration frequencies:
        </p>
        <MathBlock
          tex={String.raw`-k\,\nabla T \cdot \mathbf{n} = h_{\text{aero}}(T - T_{\text{aw}}) + \varepsilon \sigma (T^4 - T_{\text{sky}}^4), \qquad \mathbf{K}_{ff}\boldsymbol{\phi}_i = \omega_i^2 \mathbf{M}_{ff}\boldsymbol{\phi}_i`}
          eqNumber="7.1"
          caption="Combined reentry air heating plus radiative cooling, paired with 3D vibration frequency extraction."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 7.1"
        caption="Titanium material properties and Mach 4 reentry test conditions."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Titanium Alloy', val: 'Ti-6Al-4V Grade 5 (Strength limit = 880 MPa)' },
          { param: 'Leading-Edge Heating', val: '1,150 K supersonic air + radiation cooling' },
          { param: 'Aerodynamic Pressure / Drag', val: '85 kPa leading pressure + 18 kPa cell shear' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="7.3" title="Reentry Temperatures, Strength & Flutter Margin">
        <p>
          Leading edges peak at <strong>{tMax}</strong> (625 C) while the bolted drive shaft stays cool at{' '}
          <strong>{tMin}</strong>. Under combined heat and supersonic air loads, the fin tip bends by{' '}
          <strong>{maxDisp}</strong> and reaches <strong>{maxVm}</strong> peak stress, giving a{' '}
          <strong>{fos}x safety margin</strong>. The lowest natural bending mode sits at{' '}
          <strong>{freqs[0].toFixed(1)} Hz</strong>, giving high stiffness against aerodynamic flutter.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 7.2"
        caption="Summary of reentry temperatures, structural safety margin, and 3D vibration speeds."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Temperature Range', value: `${tMin} to ${tMax}`, notes: 'Hot glowing leading edges (625 C) vs cool shaft' },
          { metric: 'Max Tip Deflection', value: maxDisp, notes: 'Stiff waffle frame resists supersonic drag' },
          { metric: 'Peak Stress / Safety Margin', value: `${maxVm} / ${fos}x`, notes: `Over ${fos}x margin below Ti-6Al-4V bending limit` },
          { metric: 'Modes 1 to 3 (Vibration)', value: `${freqs[0].toFixed(1)} / ${freqs[1].toFixed(1)} / ${freqs[2].toFixed(1)} Hz`, notes: 'First flap, torsion, and edgewise modes' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/grid_fin_contour_fields.png"
          alt="3D isometric reentry temperature, coupled Von Mises stress, and tip deflection contours on the titanium grid fin"
          figureNumber="Figure 7.2"
          caption="3D isometric contours of Mach 4 reentry temperature (320 K to 898 K), coupled Von Mises stress (182.1 MPa peak), and tip deflection (2.64 mm)."
        />
        <StaticFigure
          src="./assets/images/pub/grid_fin_spanwise_thermal_stress.png"
          alt="Spanwise reentry temperature, Von Mises stress, and deflection profiles along the grid fin"
          figureNumber="Figure 7.3"
          caption="Spanwise profiles from the drive shaft root (x = 0 mm) to the lattice tip (x = 280 mm) under Mach 4 aero-heating."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/grid_fin_temp_strength_margin.png"
            alt="Ti-6Al-4V elevated-temperature yield knockdown curve vs all 30,239 mesh nodes"
            figureNumber="Figure 7.4"
            caption="Hot-titanium MMPDS yield knockdown curve compared against all 30,239 solver nodes across 320 K to 898 K."
          />
          <StaticFigure
            src="./assets/images/pub/grid_fin_modal_flutter.png"
            alt="Grid fin 4-mode natural frequencies vs booster acoustic buffet band"
            figureNumber="Figure 7.5"
            caption="First four 3D natural vibration frequencies clearing the 20 to 120 Hz booster acoustic and buffet band."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
