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

export const SuspensionUprightPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.suspension_upright;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '80,043';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '26,681';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '15,056';
  const maxDisp = meta?.max_disp_mm ? `${Number(meta.max_disp_mm).toFixed(3)} mm` : '0.302 mm';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '91.8 MPa';
  const fos = meta?.fos ? Number(meta.fos).toFixed(2) : '5.48';
  const ovalUm = meta?.bearing_ovalization_um ? `${Number(meta.bearing_ovalization_um).toFixed(1)} um` : '53.2 um';

  return (
    <MonographChapter
      chapterLabel="Chapter 11 · Case Study 11"
      title="Motorsport Suspension Upright (Wheel Hub Knuckle)"
      lead="Every bump, cornering force, and braking torque on a race car tire passes through one sculpted aluminum hub upright. This 3D study tests a weight-relieved 7075-T6 knuckle under simultaneous 3g bump, 1.5g cornering, and 1.5g braking loads."
    >
      <StudyMetadataStrip
        cadFile="suspension_upright.step"
        driverFile="main_suspension_upright.cpp"
        meshSummary="3D T10 Al 7075-T6"
        solverSummary="3D Multi-Axis Track Loads"
      />
      <ReportSection number="11.1" title="Where All Tire Forces Meet">
        <MarginNote label="Bearing Fit">
          Combined 3g bump + 1.5g cornering + 1.5g braking keeps bearing bore ovality at 53.2 um with 5.48x yield margin.
        </MarginNote>
        <p>
          The suspension upright (or steering knuckle) connects the spinning wheel bearing and brake caliper to the
          upper wishbone, lower wishbone, and steering tie-rod. Motorsport teams CNC-machine away extra aluminum using
          lightening pockets to cut unsprung weight while keeping the wheel bearing stiff and round.
        </p>
        <p>
          CrucibleFEA models a 7075-T6 upright (<code className="text-xs">suspension_upright.step</code>) with upper and
          lower ball-joint bosses, a tapered steering arm, twin brake caliper mounting ears, and triangular weight-relief pockets (
          {nodes} nodes, {elems} blocks, {dofs} unknowns).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="suspension_upright.json"
          figureNumber="Figure 11.1"
          caption="Interactive 3D motorsport suspension upright under simultaneous bump, cornering, and braking loads."
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="11.2" title="Multi-Axis Track Loads & Bearing Roundness">
        <p>
          With the upper wishbone, lower wishbone, and steering tie-rod bores held fixed, CrucibleFEA applies an 8.5 kN
          vertical bump force, 4.2 kN sideways cornering force, and 4.2 kN braking force on the central wheel-bearing
          bore, plus 3.6 kN of brake-caliper reaction force on the rear caliper ears, then checks bearing roundness:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{F}_{\text{hub}} = \begin{bmatrix} -4.2 \\ +8.5 \\ +4.2 \end{bmatrix}\text{ kN}, \qquad \Delta D_{\text{oval}} = 2\left(\max_{\Gamma_b} u_r - \min_{\Gamma_b} u_r\right)`}
          eqNumber="11.1"
          caption="Combined 3-axis tire load vector and wheel-bearing bore out-of-roundness check."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 11.1"
        caption="7075-T6 upright properties and combined motorsport loadcase."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Upright Alloy', val: 'Aluminum 7075-T6 (Strength limit = 503 MPa)' },
          { param: 'Vertical / Cornering / Braking', val: '8.5 kN (3g) / 4.2 kN (1.5g) / 4.2 kN (1.5g)' },
          { param: 'Brake Caliper Reaction', val: '3.6 kN tangential load on twin rear ears' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="11.3" title="Stiffness, Safety Margin & Bearing Fit">
        <p>
          Under full combined track loads, maximum deflection stays at just <strong>{maxDisp}</strong> and peak Von
          Mises stress reaches <strong>{maxVm}</strong>, delivering a <strong>{fos}x safety margin</strong>. The 60 mm
          wheel-bearing bore stays circular within <strong>{ovalUm}</strong> (0.067 mm), ensuring smooth wheel-bearing
          operation under peak cornering.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 11.2"
        caption="Summary of upright deflection, strength margin, and bearing roundness."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Max Upright Deflection', value: maxDisp, notes: 'High stiffness preserves suspension alignment' },
          { metric: 'Peak Combined Stress', value: maxVm, notes: 'Combined 3g bump + cornering + braking' },
          { metric: 'Safety Margin (Factor of Safety)', value: `${fos}x`, notes: 'Wide fatigue and impact margin on 7075-T6' },
          { metric: 'Bearing Bore Out-of-Roundness', value: ovalUm, notes: 'Diameter distortion stays under 0.07 mm' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/upright_contour_fields.png"
          alt="3D isometric Von Mises stress and total deflection contours on the motorsport suspension upright"
          figureNumber="Figure 11.2"
          caption="3D isometric contours of combined track-load Von Mises stress (91.8 MPa peak) and deflection (0.30 mm max)."
        />
        <StaticFigure
          src="./assets/images/pub/upright_loadpath_stress_map.png"
          alt="Motorsport suspension upright mid-plane Von Mises stress and deflection maps"
          figureNumber="Figure 11.3"
          caption="Mid-plane load path stress (91.8 MPa peak) and structural deflection (0.30 mm) across the pocketed CNC upright."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/upright_bearing_ovalization.png"
            alt="Polar wheel-bearing bore radial ovalization profile"
            figureNumber="Figure 11.4"
            caption="Exaggerated polar out-of-roundness profile of the 60 mm wheel-bearing bore (53.2 um peak-to-peak under combined track loads)."
          />
          <StaticFigure
            src="./assets/images/pub/upright_goodman_loadcases.png"
            alt="Al 7075-T6 Modified Goodman fatigue envelope and simultaneous track load summary"
            figureNumber="Figure 11.5"
            caption="Al 7075-T6 Modified Goodman infinite-life fatigue check (5.48x static FoS) and simultaneous 3g bump, cornering, and braking loads."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
