import React, { useState } from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  MonographChapter,
  ReportSection,
  StaticFigure,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

export const BipodFlexurePage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.bipod_flexure;
  const [activeMode, setActiveMode] = useState<number | undefined>(undefined);

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '38,676';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '12,892';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '6,175';
  const launchVm = meta?.launch_max_vm_mpa ? `${Number(meta.launch_max_vm_mpa).toFixed(1)} MPa` : '8.2 MPa';
  const launchFos = meta?.launch_fos ? Number(meta.launch_fos).toFixed(1) : '106.7';
  const pistonUm = meta?.thermal_piston_um ? `${Number(meta.thermal_piston_um).toFixed(1)} um` : '-12.1 um';
  const tiltUrad = meta?.thermal_tilt_urad ? `${Number(meta.thermal_tilt_urad).toFixed(2)} urad` : '0.80 urad';
  const thermVm = meta?.thermal_max_vm_mpa ? `${Number(meta.thermal_max_vm_mpa).toFixed(1)} MPa` : '167.7 MPa';

  const freqs = Array.isArray(meta?.frequencies_hz)
    ? (meta.frequencies_hz as number[])
    : [1709.94, 1710.42, 2466.32, 2780.43, 2782.18, 3641.12];

  const modeButtons: Array<{ label: string; idx: number | undefined }> = [
    { label: 'Launch Stress (15g)', idx: undefined },
    { label: `Mode 1 (${freqs[0].toFixed(0)} Hz)`, idx: 0 },
    { label: `Mode 2 (${freqs[1].toFixed(0)} Hz)`, idx: 1 },
    { label: `Mode 3 (${freqs[2].toFixed(0)} Hz)`, idx: 2 },
    { label: `Mode 4 (${freqs[3].toFixed(0)} Hz)`, idx: 3 },
  ];

  return (
    <MonographChapter
      chapterLabel="Chapter 04 · Spacecraft Opto-Mechanical Structures"
      title="Spacecraft Star Tracker Bipod Flexure Mount"
      lead="Monolithic Ti-6Al-4V kinematic bipod flexure evaluated across three qualification regimes: 15g/6g launch loads, 3D consistent-mass modal dynamics, and on-orbit bus thermal distortion isolation."
    >
      <ReportSection number="4.1" title="Kinematic Flexure Design & Qualification Scope">
        <p>
          Precision spacecraft optical payloads such as star trackers and telescope mirrors require high structural
          stiffness to survive launch vibrations while remaining kinematically decoupled from radial thermal expansion of
          the aluminum spacecraft bus. Three 120-degree bipod blade pairs provide six degrees of constraint without
          over-constraining radial bus growth.
        </p>
        <p>
          The monolithic Ti-6Al-4V mount (<code className="text-xs">bipod_flexure.geo</code>) is discretized into{' '}
          {nodes} nodes and {elems} quadratic T10 elements ({dofs} DOFs) and qualified across three coupled loadcases:
          combined 15g axial and 6g lateral launch inertia with a 2.5 kg payload, 3D modal frequency extraction, and a
          +60 K aluminum bus thermal soak.
        </p>
      </ReportSection>

      <WideBand>
        <div className="mb-3 flex flex-wrap items-center gap-2">
          <span className="font-mono text-xs uppercase tracking-wider text-[var(--ink-muted)]">
            Display State:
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
          datasetFile="bipod_flexure.json"
          figureNumber="Figure 4.1"
          caption="Interactive 3D Ti-6Al-4V bipod flexure mount. Switch between the 15g launch stress state and the first four 3D natural vibration mode shapes."
          defaultField="von_mises"
          defaultColormap="turbo"
          externalModeIndex={activeMode}
        />
      </WideBand>

      <ReportSection number="4.2" title="3D T10 Modal & Optical Pointing Formulations">
        <p>
          Natural frequencies and 3D mode shapes are extracted via subspace iteration on the exact Dirichlet-eliminated
          stiffness and consistent T10 mass matrices, integrated using 27-point Duffy Gauss-Legendre quadrature and
          factored once with <code className="text-xs">EigenLDLTFactor</code>. Optical ring pointing tilt under thermal
          bus expansion is quantified by least-squares plane fitting over all top-ring nodes:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{K}_{ff}\boldsymbol{\phi}_i = \omega_i^2 \mathbf{M}_{ff}\boldsymbol{\phi}_i, \qquad u_z(x, y) \approx \bar{u}_z + \theta_y x - \theta_x y, \qquad \theta_{\text{tilt}} = \sqrt{\theta_x^2 + \theta_y^2}`}
          eqNumber="4.1"
          caption="3D generalized eigenproblem and optical mounting ring piston/tilt plane fit."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 4.1"
        caption="Ti-6Al-4V material specification and spacecraft qualification loadcases."
        columns={[
          { key: 'param', header: 'Parameter' },
          { key: 'val', header: 'Specification', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Titanium Alloy (Grade 5)', val: 'Ti-6Al-4V (E = 113.8 GPa, nu = 0.342, rho = 4,430 kg/m^3)' },
          { param: 'Tensile Yield Strength (Sy)', val: '880.0 MPa' },
          { param: 'Launch Qualification Load', val: '15g (-Z) + 6g (+X) with 2.5 kg star tracker' },
          { param: 'On-Orbit Thermal Bus Soak', val: 'dT_bus = +60 K on Al 6061 bus (alpha = 23.0e-6 /K)' },
          { param: 'Mesh Discretization', val: `${nodes} nodes / ${elems} T10 (${dofs} DOFs)` },
        ]}
      />

      <ReportSection number="4.3" title="Verification Results: Stiffness, Launch & Pointing">
        <p>
          Under 15g axial plus 6g lateral launch inertia, peak Von Mises stress in the Ti-6Al-4V blades reaches only{' '}
          <strong>{launchVm}</strong> (factor of safety <strong>{launchFos}</strong>). The 3D modal solver captures the
          expected degenerate lateral bending pair at <strong>{freqs[0].toFixed(2)} Hz</strong> and{' '}
          <strong>{freqs[1].toFixed(2)} Hz</strong> (within 0.03% symmetry), well above standard 100 Hz launch-vehicle
          fundamental frequency requirements.
        </p>
        <p>
          When the aluminum spacecraft bus expands radially by +60 K, the flexure blades absorb the mismatch cleanly at{' '}
          <strong>{thermVm}</strong> peak stress (FoS 5.25), limiting optical ring axial piston to{' '}
          <strong>{pistonUm}</strong> and pointing tilt error to <strong>{tiltUrad}</strong>.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 4.2"
        caption="Launch margin, 6-mode 3D natural frequencies, and thermal isolation KPIs."
        columns={[
          { key: 'metric', header: 'Qualification Metric' },
          { key: 'value', header: 'CrucibleFEA Value', align: 'right', mono: true },
          { key: 'notes', header: 'Engineering Basis' },
        ]}
        rows={[
          { metric: 'Launch Peak Stress / FoS', value: `${launchVm} / ${launchFos}`, notes: '15g axial + 6g lateral + 2.5 kg payload' },
          { metric: 'Modes 1 & 2 (Lateral Bending)', value: `${freqs[0].toFixed(1)} / ${freqs[1].toFixed(1)} Hz`, notes: 'Degenerate 3-fold symmetric pair (>100 Hz req)' },
          { metric: 'Mode 3 (Torsional / Axial)', value: `${freqs[2].toFixed(1)} Hz`, notes: 'Consistent T10 mass subspace iteration' },
          { metric: 'Modes 4 & 5 (Second Bending)', value: `${freqs[3].toFixed(1)} / ${freqs[4].toFixed(1)} Hz`, notes: 'Higher-order blade S-bending pair' },
          { metric: 'Optical Piston / Pointing Tilt', value: `${pistonUm} / ${tiltUrad}`, notes: '+60 K Al bus CTE mismatch isolation' },
        ]}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/bipod_modal_spectrum.png"
            alt="6-mode natural frequency spectrum vs launch cutoff"
            figureNumber="Figure 4.2"
            caption="Six-mode natural frequency spectrum demonstrating >17x separation above the 100 Hz launch acoustic cutoff."
          />
          <StaticFigure
            src="./assets/images/pub/bipod_loadcase_comparison.png"
            alt="15g launch vs cryogenic thermal soak stress envelope"
            figureNumber="Figure 4.3"
            caption="Multi-load-case stress comparison against Ti-6Al-4V yield strength (880 MPa)."
          />
        </div>
        <div className="pt-4">
          <StaticFigure
            src="./assets/images/pub/bipod_optical_pad_map.png"
            alt="Optical mirror interface plane vertical deflection map"
            figureNumber="Figure 4.4"
            caption="Top mounting-pad vertical displacement map confirming uniform piston and minimal optical tilt."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
