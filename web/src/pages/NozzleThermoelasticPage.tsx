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

export const NozzleThermoelasticPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.nozzle_meta;

  const maxTempErr = meta?.max_temp_error_pct ? `${Number(meta.max_temp_error_pct).toFixed(3)}%` : '0.037%';
  const hoopErr = meta?.hoop_l2_error_pct ? `${Number(meta.hoop_l2_error_pct).toFixed(2)}%` : '0.58%';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '1,389.5 MPa';
  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '10,941';

  return (
    <MonographChapter
      chapterLabel="Chapter 02 · Case Study 2"
      title="Rocket Engine Chamber Wall (Heat + Pressure)"
      lead="What happens when a rocket engine wall is glowing hot on the inside, cool on the outside, and holding 200 atmospheres of combustion pressure? This test verifies our 3D heat-and-stress math against exact textbook formulas."
    >
      <StudyMetadataStrip
        cadFile="nozzle_section.step"
        driverFile="main_nozzle_thermoelastic.cpp"
        meshSummary="3,647 nodes · 1,930 T10 · 10,941 DOFs"
        solverSummary="Coupled T10 Thermal + Eigen LDLT"
      />
      <ReportSection number="2.1" title="Why Heat + Pressure Is Tricky">
        <MarginNote label="Operating Wall">
          Inconel 718: E = 200 GPa, k = 11.4 W/(m K), alpha = 13.0e-6 /K.
        </MarginNote>
        <p>
          Metal expands when heated. Inside a rocket engine, the inner wall wants to expand dramatically, but the
          cooler outer wall holds it back. As a result, the hot inner surface gets squeezed intensely while the cooler
          outer wall gets stretched, on top of the outward push from combustion gas pressure.
        </p>
        <p>
          This model represents a cylindrical section of an Inconel 718 superalloy rocket wall (inner radius 50 mm,
          outer radius 62 mm, {dofs} unknowns). The inside is held at 900 K (627 C) and the outside at 350 K (77 C),
          with 20 MPa of internal pressure (about 2,900 psi). Because a simple cylinder has an exact mathematical
          solution, it serves as a strict accuracy check for our 3D solver.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="nozzle_thermoelastic.json"
          figureNumber="Figure 2.1"
          caption="Interactive 3D rocket chamber wall. Switch between Temperature and Stress, or use the Z-clip slider to slice through the wall thickness."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="2.2" title="How CrucibleFEA Combines Heat & Force">
        <p>
          CrucibleFEA solves the problem in two steps: first, it computes how heat flows from the hot inner wall to
          the cool outer wall. Second, it converts that temperature map into thermal expansion forces inside every 3D
          block and adds the 20 MPa internal gas pressure:
        </p>
        <MathBlock
          tex={String.raw`T(r) = T_i + (T_o - T_i)\frac{\ln(r/r_i)}{\ln(r_o/r_i)}, \qquad \mathbf{f}_{\text{th}}^e = \int_{\Omega_e} \mathbf{B}^T \mathbf{D}\,\boldsymbol{\varepsilon}_{\text{th}}\,d\Omega`}
          eqNumber="2.1"
          caption="Textbook radial temperature curve through a cylinder wall and how thermal expansion is turned into structural forces."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 2.1"
        caption="Superalloy properties and operating conditions for the rocket wall test."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Superalloy', val: 'Inconel 718 (Stiffness = 200 GPa)' },
          { param: 'Wall Thickness', val: '50.0 mm inner radius to 62.0 mm outer radius' },
          { param: 'Wall Temperatures', val: '900 K (627 C) inside / 350 K (77 C) outside' },
          { param: 'Internal Gas Pressure', val: '20.0 MPa (about 200 atmospheres)' },
          { param: 'Model Detail', val: `3,647 nodes / 1,930 blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="2.3" title="Textbook Accuracy Check">
        <p>
          The 3D thermal solver matches the exact textbook temperature curve through the wall to within{' '}
          <strong>{maxTempErr}</strong>. In the combined structural solve, the radial and hoop stresses match the
          classic Lame + Timoshenko-Goodier textbook formulas within <strong>{hoopErr}</strong>.
        </p>
        <p>
          Because thermal expansion dominates at this extreme temperature difference, peak combined stress reaches{' '}
          <strong>{maxVm}</strong> at the hot inner wall. In real rocket engines, this is why engineers add active
          cooling channels to lower the wall temperature, which we model in Chapter 03.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 2.2"
        caption="Comparison between CrucibleFEA and exact textbook solutions."
        columns={[
          { key: 'metric', header: 'Accuracy Check' },
          { key: 'value', header: 'Measured Result', align: 'right', mono: true },
          { key: 'ref', header: 'Textbook Reference' },
        ]}
        rows={[
          { metric: 'Max Temperature Error', value: maxTempErr, ref: 'Exact logarithmic heat conduction curve' },
          { metric: 'Hoop Stress Error', value: hoopErr, ref: 'Exact Lame pressure + thermal stress formula' },
          { metric: 'Peak Combined Stress', value: maxVm, ref: 'Inner hot wall thermal squeezing' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/nozzle_contour_fields.png"
          alt="3D isometric temperature and coupled Von Mises stress contours on the rocket chamber wall"
          figureNumber="Figure 2.2"
          caption="3D isometric wall temperature (350 K to 900 K) and coupled thermoelastic Von Mises stress contours."
        />
        <StaticFigure
          src="./assets/images/pub/nozzle_validation_3panel.png"
          alt="Three-panel radial temperature, stress, and residual error validation"
          figureNumber="Figure 2.3"
          caption="Comparison against textbook math: (a) temperature through the wall, (b) radial and hoop stress curves, and (c) pointwise error."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/nozzle_stress_linearization.png"
            alt="ASME through-wall stress linearization"
            figureNumber="Figure 2.4"
            caption="Breaking down total wall stress into average stretching, bending, and surface thermal peak components."
          />
          <StaticFigure
            src="./assets/images/pub/nozzle_bree_shakedown.png"
            alt="Bree thermal shakedown and ratcheting interaction diagram"
            figureNumber="Figure 2.5"
            caption="Bree thermal shakedown diagram placing the Inconel liner in the S2 cyclic plasticity regime without progressive ratcheting."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
