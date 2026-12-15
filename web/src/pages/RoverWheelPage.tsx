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

export const RoverWheelPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.rover_wheel;
  const [activeMode, setActiveMode] = useState<number | undefined>(undefined);

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '76,455';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '25,485';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '12,957';
  const flexMm = meta?.radial_flex_mm ? `${Number(meta.radial_flex_mm).toFixed(3)} mm` : '0.218 mm';
  const kWheel = meta?.wheel_stiffness_n_mm ? `${Number(meta.wheel_stiffness_n_mm).toLocaleString(undefined, { maximumFractionDigits: 0 })} N/mm` : '11,488 N/mm';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '75.6 MPa';
  const fos = meta?.fos ? Number(meta.fos).toFixed(1) : '11.6';
  const freqs = Array.isArray(meta?.frequencies_hz)
    ? (meta.frequencies_hz as number[])
    : [204.62, 402.07, 402.47, 481.61];

  const modeButtons: Array<{ label: string; idx: number | undefined }> = [
    { label: 'Rock Impact Stress', idx: undefined },
    { label: `Mode 1 (${freqs[0].toFixed(0)} Hz)`, idx: 0 },
    { label: `Mode 2 (${freqs[1].toFixed(0)} Hz)`, idx: 1 },
    { label: `Mode 3 (${freqs[2].toFixed(0)} Hz)`, idx: 2 },
    { label: `Mode 4 (${freqs[3].toFixed(0)} Hz)`, idx: 3 },
  ];

  return (
    <MonographChapter
      chapterLabel="Chapter 10 · Case Study 10"
      title="Mars Rover Compliant Titanium Flex Wheel"
      lead="Rubber tires crack and deflate in the freezing Martian vacuum. Instead, planetary rovers roll on titanium wheels with curved C-spring spokes that flex over sharp rocks like built-in shock absorbers."
    >
      <StudyMetadataStrip
        cadFile="rover_wheel.step"
        driverFile="main_rover_wheel.cpp"
        meshSummary="3D T10 Ti-6Al-4V"
        solverSummary="3D Impact + Modal"
      />
      <ReportSection number="10.1" title="Built-In Suspension Without Rubber Tires">
        <MarginNote label="Mars Mobility">
          2.5 kN rock strike flexes the outer drum by 0.218 mm (11.5 kN/mm spring rate) with 11.6x titanium yield margin.
        </MarginNote>
        <p>
          On Mars, temperatures swing by 100 C every day and sharp volcanic rocks chew through thin metal drums. To
          soften impacts without pneumatic rubber, rover wheels connect an outer cleated titanium rim to a central
          drive hub using six curved spring spokes that flex radially and laterally.
        </p>
        <p>
          CrucibleFEA models a 320 mm diameter titanium rover wheel (<code className="text-xs">rover_wheel.step</code>)
          with 24 traction grousers, an 8-bolt flanged hub, and six C-spring spokes ({nodes} nodes, {elems} blocks, {dofs} unknowns), holding the
          central axle hub fixed while applying a 2,500 N upward rock impact plus 600 N of sideways slope force on the
          bottom tread.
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
          datasetFile="rover_wheel.json"
          figureNumber="Figure 10.1"
          caption="Interactive 3D Mars rover titanium wheel. Inspect how the curved spokes absorb a rock impact, or click Mode 1 to 4 above to animate 3D wheel vibration shapes."
          defaultField="von_mises"
          defaultColormap="turbo"
          externalModeIndex={activeMode}
        />
      </WideBand>

      <ReportSection number="10.2" title="Measuring Spring Rate & Wheel Vibration">
        <p>
          CrucibleFEA computes the effective radial spring stiffness of the wheel under rock impact and extracts the
          first four 3D vibration modes to verify structural dynamics:
        </p>
        <MathBlock
          tex={String.raw`k_{\text{wheel}} = \frac{F_{\text{rock}}}{\Delta_{\text{rim}}}, \qquad \mathbf{K}_{ff}\boldsymbol{\phi}_i = \omega_i^2 \mathbf{M}_{ff}\boldsymbol{\phi}_i`}
          eqNumber="10.1"
          caption="Wheel radial spring rate and 3D natural vibration equation."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 10.1"
        caption="Titanium rover wheel properties and rock-climb impact loads."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Wheel Material', val: 'Ti-6Al-4V Grade 5 (Strength limit = 880 MPa)' },
          { param: 'Geometry', val: '320 mm OD rim, 12 cleats, 6 C-spring spokes' },
          { param: 'Rock-Climb Impact Load', val: '2,500 N radial + 600 N lateral on bottom patch' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="10.3" title="Impact Cushioning & Safety Margin">
        <p>
          Under the 2,500 N rock-climb load, the bottom tread flexes inward by <strong>{flexMm}</strong> (an effective
          spring rate of <strong>{kWheel}</strong>) while peak stress in the curved titanium spokes reaches only{' '}
          <strong>{maxVm}</strong>, giving a <strong>{fos}x safety margin</strong>. The 3D modal solver captures a
          clean axial drum mode at <strong>{freqs[0].toFixed(1)} Hz</strong> followed by a symmetric radial bending pair
          at <strong>{freqs[1].toFixed(1)} Hz</strong> and <strong>{freqs[2].toFixed(1)} Hz</strong>.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 10.2"
        caption="Summary of wheel spring flex, stress margin, and 3D vibration speeds."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Radial Rim Flex / Stiffness', value: `${flexMm} / ${kWheel}`, notes: 'Curved spokes act as built-in suspension' },
          { metric: 'Peak Stress / Safety Margin', value: `${maxVm} / ${fos}x`, notes: 'Massive margin for rocky Martian terrain' },
          { metric: 'Mode 1 (Hub-Rim Axial)', value: `${freqs[0].toFixed(1)} Hz`, notes: 'Lowest natural frequency of the wheel' },
          { metric: 'Modes 2 & 3 (Radial Bending)', value: `${freqs[1].toFixed(1)} / ${freqs[2].toFixed(1)} Hz`, notes: 'Symmetric 6-spoke vibration pair' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/rover_wheel_contour_fields.png"
          alt="3D isometric Von Mises stress and rock-impact deflection contours on the Mars rover flex wheel"
          figureNumber="Figure 10.2"
          caption="3D isometric contours of C-spring spoke Von Mises stress (75.6 MPa peak) and radial rim deflection (0.218 mm flex) under 2.5 kN rock strike."
        />
        <StaticFigure
          src="./assets/images/pub/rover_wheel_radial_stiffness.png"
          alt="Polar outer-rim deflection under 2.5 kN rock impact and equivalent spring rate curve"
          figureNumber="Figure 10.3"
          caption="Polar rim compliance under a 2.5 kN Martian rock impact (0.218 mm flex) and equivalent 11,488 N/mm radial spring rate."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/rover_wheel_spoke_stress.png"
            alt="Radial Von Mises stress distribution along the six titanium C-spring spokes"
            figureNumber="Figure 10.4"
            caption="Radial stress distribution across the six C-spring spokes (75.6 MPa peak, 11.6x safety margin below titanium yield)."
          />
          <StaticFigure
            src="./assets/images/pub/rover_wheel_modal_spectrum.png"
            alt="Mars rover flex-wheel 4-mode vibration spectrum vs launch and traverse bands"
            figureNumber="Figure 10.5"
            caption="First four 3D natural vibration frequencies clearing both Mars traverse excitation (1 to 30 Hz) and launch acoustics."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
