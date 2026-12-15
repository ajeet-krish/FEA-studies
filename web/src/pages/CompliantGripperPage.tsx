import React from 'react';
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

export const CompliantGripperPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.compliant_gripper;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '51,609';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '17,203';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '9,205';
  const strokeMm = meta?.input_stroke_mm ? `${Number(meta.input_stroke_mm).toFixed(2)} mm` : '0.43 mm';
  const closureMm = meta?.jaw_closure_mm ? `${Number(meta.jaw_closure_mm).toFixed(2)} mm` : '3.22 mm';
  const ampRatio = meta?.amplification_ratio ? `${Number(meta.amplification_ratio).toFixed(1)}x` : '7.5x';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '234.9 MPa';
  const fosYield = meta?.fos_yield ? Number(meta.fos_yield).toFixed(2) : '3.75';
  const fosFatigue = meta?.fos_fatigue ? Number(meta.fos_fatigue).toFixed(2) : '1.92';

  return (
    <MonographChapter
      chapterLabel="Chapter 09 · Case Study 9"
      title="Monolithic Compliant Robotic Gripper"
      lead="Zero gears, zero bearings, and zero assembly screws: this single-piece titanium robot gripper pinches shut by bending thin living-hinge flexures, amplifying a tiny 0.4 mm pull into a 3.2 mm jaw closure."
    >
      <StudyMetadataStrip
        cadFile="compliant_gripper.step"
        driverFile="main_compliant_gripper.cpp"
        meshSummary="3D T10 Ti-6Al-4V"
        solverSummary="3D Flexure Kinematics + Fatigue"
      />
      <ReportSection number="9.1" title="Why Robots Use Single-Piece Flexible Mechanisms">
        <MarginNote label="Zero Backlash">
          Living-hinge flexures deliver 7.55x jaw stroke amplification with 1.92x infinite-life Goodman fatigue margin.
        </MarginNote>
        <p>
          Traditional robot grippers rely on pins, gears, and bearings that suffer from backlash, friction, and dust wear.
          A compliant mechanism replaces all moving joints with thin, precision-machined living hinges that bend
          elastically like springs. Because it is one solid piece of titanium, it has zero backlash and never needs
          lubrication.
        </p>
        <p>
          CrucibleFEA simulates the 3D titanium gripper (<code className="text-xs">compliant_gripper.step</code>, {nodes}{' '}
          nodes, {elems} curved blocks, {dofs} unknowns), bolting the flat rear base and pulling backward on the central
          actuator pin hole with 1,200 N of force.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="compliant_gripper.json"
          figureNumber="Figure 9.1"
          caption="Interactive 3D compliant robot gripper. Notice how stress concentrates cleanly inside the thin living-hinge blades while the rigid jaw tips swing inward to pinch."
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="9.2" title="Measuring Motion Amplification & Fatigue Life">
        <p>
          The key design metric for any compliant gripper is how much jaw motion you get per millimeter of actuator pull,
          and whether the thin bending hinges stay safely below titanium's infinite-life fatigue limit (450 MPa) so the
          gripper can open and close millions of times:
        </p>
        <MathBlock
          tex={String.raw`\Delta_{\text{jaw}} = u_{y,\text{bot}} - u_{y,\text{top}}, \qquad R_{\text{amp}} = \frac{\Delta_{\text{jaw}}}{|u_{x,\text{in}}|}, \qquad \text{FoS}_{\text{fatigue}} = \frac{S_e}{\sigma_{\text{vM},\max}}`}
          eqNumber="9.1"
          caption="Jaw pinch closure, motion amplification ratio, and infinite-life fatigue safety check."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 9.1"
        caption="Titanium gripper properties and actuator load setup."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Titanium Alloy', val: 'Ti-6Al-4V (Yield 880 MPa, Fatigue limit 450 MPa)' },
          { param: 'Hinge Blade Thickness', val: '2.8 mm monolithic living-hinge flexures' },
          { param: 'Actuator Pull Force', val: '1,200 N (-X pull on central pin bore)' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="9.3" title="Pinch Stroke & Million-Cycle Durability">
        <p>
          Pulling the central tab backward by just <strong>{strokeMm}</strong> swings both jaws inward by{' '}
          <strong>{closureMm}</strong>, achieving a <strong>{ampRatio}</strong> mechanical stroke amplification. Peak
          stress in the living hinges reaches <strong>{maxVm}</strong>, giving a <strong>{fosYield}x yield margin</strong>{' '}
          and a <strong>{fosFatigue}x infinite-life fatigue margin</strong>.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 9.2"
        caption="Summary of jaw motion amplification and hinge durability."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Actuator Pull Stroke', value: strokeMm, notes: 'Backward travel of central pull pin' },
          { metric: 'Total Jaw Pinch Closure', value: closureMm, notes: 'Combined inward travel of both jaw pads' },
          { metric: 'Motion Amplification', value: ampRatio, notes: 'Jaws close 7.5x farther than actuator moves' },
          { metric: 'Peak Hinge Stress / Fatigue', value: `${maxVm} / ${fosFatigue}x`, notes: 'Safe for millions of repeated grip cycles' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/gripper_contour_fields.png"
          alt="3D isometric 5x deformed Von Mises stress and displacement contours on the compliant robotic gripper"
          figureNumber="Figure 9.2"
          caption="3D isometric contours (5x deformed scale) showing living-hinge Von Mises stress (234.9 MPa peak) and jaw pinch displacement (3.17 mm closure)."
        />
        <StaticFigure
          src="./assets/images/pub/gripper_kinematics_amplification.png"
          alt="Compliant gripper stroke amplification curve and 6x exaggerated deformed pinch shape"
          figureNumber="Figure 9.3"
          caption="Kinematic stroke amplification (7.55x gain) compared with Howell pseudo-rigid-body scaling and 6x exaggerated deformed pinch shape."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/gripper_hinge_stress_profile.png"
            alt="Longitudinal living-hinge Von Mises stress profile along compliant gripper"
            figureNumber="Figure 9.4"
            caption="Longitudinal stress profile showing clean bending localization at the machined living hinges (234.9 MPa peak)."
          />
          <StaticFigure
            src="./assets/images/pub/gripper_goodman_fatigue.png"
            alt="Ti-6Al-4V Modified Goodman infinite-life fatigue diagram"
            figureNumber="Figure 9.5"
            caption="Ti-6Al-4V Modified Goodman fatigue check confirming a 1.92x endurance margin for over 10 million pinch cycles."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
