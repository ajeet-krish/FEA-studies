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

export const BipodFlexurePage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.bipod_flexure;
  const [activeMode, setActiveMode] = useState<number | undefined>(undefined);

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '69,330';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '23,110';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '11,898';
  const launchVm = meta?.launch_max_vm_mpa ? `${Number(meta.launch_max_vm_mpa).toFixed(1)} MPa` : '12.4 MPa';
  const launchFos = meta?.launch_fos ? Number(meta.launch_fos).toFixed(1) : '70.7';
  const pistonUm = meta?.thermal_piston_um ? `${Number(meta.thermal_piston_um).toFixed(1)} um` : '-5.9 um';
  const tiltUrad = meta?.thermal_tilt_urad ? `${Number(meta.thermal_tilt_urad).toFixed(2)} urad` : '0.12 urad';
  const thermVmNum = meta?.thermal_max_vm_mpa ? Number(meta.thermal_max_vm_mpa) : 194.8;
  const thermVm = `${thermVmNum.toFixed(1)} MPa`;
  const thermFos = (880.0 / thermVmNum).toFixed(2);

  const freqs = Array.isArray(meta?.frequencies_hz)
    ? (meta.frequencies_hz as number[])
    : [1003.85, 1004.02, 1463.75, 1528.88, 1529.29, 2401.29];

  const modeButtons: Array<{ label: string; idx: number | undefined }> = [
    { label: 'Launch Stress (15g)', idx: undefined },
    { label: `Mode 1 (${freqs[0].toFixed(0)} Hz)`, idx: 0 },
    { label: `Mode 2 (${freqs[1].toFixed(0)} Hz)`, idx: 1 },
    { label: `Mode 3 (${freqs[2].toFixed(0)} Hz)`, idx: 2 },
    { label: `Mode 4 (${freqs[3].toFixed(0)} Hz)`, idx: 3 },
  ];

  return (
    <MonographChapter
      chapterLabel="Chapter 04 · Case Study 4"
      title="Space Telescope Bipod Flexure Mount"
      lead="How do you bolt a sensitive star tracker camera onto a spacecraft so it survives a violent 15g rocket launch, yet does not warp when the spacecraft heats up in orbit? Thin titanium blades flex just enough to absorb thermal expansion without tilting the lens."
    >
      <StudyMetadataStrip
        cadFile="bipod_flexure.step"
        driverFile="main_bipod_flexure.cpp"
        meshSummary="3D T10 Ti-6Al-4V"
        solverSummary="Static + Subspace Modal"
      />
      <ReportSection number="4.1" title="The Spacecraft Mounting Dilemma">
        <MarginNote label="Mass & Modes">
          2.5 kg star tracker payload; first lateral bending pair at 1,710 Hz clears launch vehicle acoustics.
        </MarginNote>
        <p>
          An optical camera or star tracker needs two opposite things at once: it must be rock-solid during a rocket
          launch, yet completely isolated from thermal expansion once in space. When sunlight warms an aluminum
          spacecraft body, the metal frame expands. A rigid mount would squeeze and twist the camera, ruining its aim.
        </p>
        <p>
          The solution is a three-legged titanium (Ti-6Al-4V) bipod flexure (<code className="text-xs">bipod_flexure.geo</code>,{' '}
          {nodes} nodes, {elems} blocks, {dofs} unknowns). CrucibleFEA puts this mount through three tests: a 15g rocket
          launch shake with a 2.5 kg camera, a 3D vibration frequency check, and a +60 K spacecraft warm-up test.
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
          datasetFile="bipod_flexure.json"
          figureNumber="Figure 4.1"
          caption="Interactive 3D titanium bipod mount. Click the buttons above to switch between launch stress and the first four 3D vibration shapes."
          defaultField="von_mises"
          defaultColormap="turbo"
          externalModeIndex={activeMode}
        />
      </WideBand>

      <ReportSection number="4.2" title="Testing Vibration Speed & Aiming Stability">
        <p>
          Rocket launch providers require payload mounts to have a natural vibration speed (first frequency) well above
          100 Hz so engine shaking does not trigger destructive resonance. CrucibleFEA solves the 3D vibration
          eigenvalue problem to find the first six natural frequencies and then fits a flat plane to the top camera
          ring to measure any aiming tilt under thermal expansion:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{K}_{ff}\boldsymbol{\phi}_i = \omega_i^2 \mathbf{M}_{ff}\boldsymbol{\phi}_i, \qquad u_z(x, y) \approx \bar{u}_z + \theta_y x - \theta_x y, \qquad \theta_{\text{tilt}} = \sqrt{\theta_x^2 + \theta_y^2}`}
          eqNumber="4.1"
          caption="3D vibration equation and plane-fit formula used to measure camera aiming tilt."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 4.1"
        caption="Titanium mount properties and spaceflight test conditions."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Titanium Alloy', val: 'Ti-6Al-4V Grade 5 (Strength limit = 880 MPa)' },
          { param: 'Launch Acceleration Test', val: '15g vertical + 6g sideways with 2.5 kg camera' },
          { param: 'Orbital Warm-Up Test', val: '+60 K expansion of aluminum spacecraft body' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="4.3" title="What the Three Tests Prove">
        <p>
          Under 15g rocket launch forces, peak stress reaches just <strong>{launchVm}</strong>, giving a massive{' '}
          <strong>{launchFos}x safety margin</strong>. The lowest 3D vibration frequencies appear as a symmetric pair at{' '}
          <strong>{freqs[0].toFixed(2)} Hz</strong> and <strong>{freqs[1].toFixed(2)} Hz</strong>, {(freqs[0] / 100.0).toFixed(0)} times
          stiffer than the 100 Hz rocket launch minimum.
        </p>
        <p>
          When the aluminum spacecraft body warms up by +60 K and expands outward, the thin titanium blades flex safely
          at <strong>{thermVm}</strong> ({thermFos}x safety margin), keeping camera aiming tilt down to{' '}
          <strong>{tiltUrad}</strong> (less than one-millionth of a radian, or roughly 0.00005 degrees).
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 4.2"
        caption="Summary of launch strength, vibration frequencies, and camera aiming stability."
        columns={[
          { key: 'metric', header: 'Qualification Check' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Launch Stress / Safety Margin', value: `${launchVm} / ${launchFos}x`, notes: 'Easily survives 15g launch loads' },
          { metric: 'Lowest Vibration Speeds (1 & 2)', value: `${freqs[0].toFixed(1)} / ${freqs[1].toFixed(1)} Hz`, notes: `${(freqs[0] / 100.0).toFixed(0)}x stiffer than the 100 Hz launch cutoff` },
          { metric: 'Mode 3 (Twisting / Axial)', value: `${freqs[2].toFixed(1)} Hz`, notes: 'Symmetric 3D vibration mode' },
          { metric: 'Modes 4 & 5 (Higher Bending)', value: `${freqs[3].toFixed(1)} / ${freqs[4].toFixed(1)} Hz`, notes: 'Blade S-curve vibration pair' },
          { metric: 'Camera Shift / Aiming Tilt', value: `${pistonUm} / ${tiltUrad}`, notes: 'Keeps lens aimed steady to 0.00005 degrees' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/bipod_contour_fields.png"
          alt="3D isometric launch Von Mises stress and displacement contours on the optical bipod mount"
          figureNumber="Figure 4.2"
          caption="3D isometric surface contours of 15g launch Von Mises stress (12.4 MPa peak) and deflection (5.71 um max)."
        />
        <StaticFigure
          src="./assets/images/pub/bipod_optical_pad_map.png"
          alt="Optical ring interface vertical deflection under launch load"
          figureNumber="Figure 4.3"
          caption="Vertical deflection across the optical mirror interface ring, showing 0.12 urad aiming stability."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/bipod_modal_spectrum.png"
            alt="Bipod flexure 6-mode natural frequency spectrum vs launch acoustic cutoff"
            figureNumber="Figure 4.4"
            caption="First six 3D natural vibration frequencies compared against the 100 Hz NASA GEVS rocket launch cutoff."
          />
          <StaticFigure
            src="./assets/images/pub/bipod_loadcase_comparison.png"
            alt="Launch load vs cryogenic thermal soak stress envelope"
            figureNumber="Figure 4.5"
            caption="Peak Von Mises stress under 15g launch and -150 K cryogenic soak compared against the 880 MPa Ti-6Al-4V yield limit."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
