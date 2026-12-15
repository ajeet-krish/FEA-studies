import React from 'react';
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

export const LugBracketPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const lug = benchmarks?.lug_bracket;

  const maxVm = lug?.max_von_mises_mpa ? `${Number(lug.max_von_mises_mpa).toFixed(2)} MPa` : '85.64 MPa';
  const fos = lug?.fos_yield ? Number(lug.fos_yield).toFixed(2) : '5.87';
  const ktn = lug?.k_tn ? Number(lug.k_tn).toFixed(2) : '2.38';
  const dofs = lug?.dof ? Number(lug.dof).toLocaleString() : '8,664';
  const solveMs = lug?.solve_ms ? `${Number(lug.solve_ms).toFixed(1)} ms` : '1,420.0 ms';

  return (
    <MonographChapter
      chapterLabel="Chapter 01 · 3D Aerospace Structural Analysis"
      title="7075-T6 Aerospace Clevis Lug Bracket"
      lead="Three-dimensional static stress and factor-of-safety assessment of a parametric OpenCASCADE lug bracket discretized with quadratic 10-node tetrahedra (T10) under distributed cosine pin-bearing pressure."
    >
      <ReportSection number="1.1" title="Problem Statement & CAD Pipeline">
        <p>
          Attachment lugs transfer primary flight and actuator loads between airframe bulkheads and clevis pins.
          Because the bore-to-edge ligament combines high hoop tension with localized bearing compression, linear
          4-node tetrahedra (T4) severely over-predict stiffness and smooth out peak bore gradients unless excessively
          refined.
        </p>
        <p>
          In this study, the parametric bracket geometry is generated via OpenCASCADE (<code className="text-xs">lug_bracket.geo</code>)
          and meshed in Gmsh v4.1 using second-order curved T10 elements (2,888 nodes, 1,452 elements, {dofs} active
          degrees of freedom). The base flange at <code className="text-xs">z = 0</code> is fully clamped while the
          pin bore carries a vertical resultant load of 15.0 kN.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="lug_bracket.json"
          figureNumber="Figure 1.1"
          caption="Interactive 3D T10 Von Mises stress and displacement field on the 7075-T6 clevis lug. Inspect the bore shoulders, toggle the undeformed reference mesh, or slice the geometry with the section clip plane."
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="1.2" title="Cosine Bearing Pressure Formulation">
        <p>
          Applying a concentrated point force at a single bore node introduces an artificial numerical singularity.
          Instead, pin contact over the upper 180 degree half-bore is represented by a physically consistent cosine
          normal pressure distribution integrated directly onto the quadratic T6 boundary faces of the T10 mesh:
        </p>
        <MathBlock
          tex={String.raw`p(\theta) = p_0 \cos(\theta), \qquad p_0 = \frac{4 F}{\pi D t}, \qquad \theta \in \left[-\frac{\pi}{2}, \frac{\pi}{2}\right]`}
          eqNumber="1.1"
          caption="Cosine bearing pressure integrated over the loaded bore arc (F = 15,000 N, bore diameter D = 30 mm, lug thickness t = 20 mm)."
        />
        <p>
          Consistent nodal load vectors are evaluated using 6-point Gauss quadrature on each curved T6 surface triangle
          in <code className="text-xs">loads_3d.hpp</code>, ensuring exact static equilibrium of the 15.0 kN vertical
          resultant with zero net transverse force.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 1.1"
        caption="Material properties, mesh discretization, and solver configuration for the 3D lug bracket."
        columns={[
          { key: 'param', header: 'Parameter' },
          { key: 'val', header: 'Specification', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Material Alloy', val: 'Aluminum 7075-T6 (E = 71.7 GPa, nu = 0.33)' },
          { param: 'Tensile Yield Strength (Sy)', val: '503.0 MPa' },
          { param: 'Element Formulation', val: '10-node quadratic tetrahedron (T10)' },
          { param: 'Mesh Size', val: `2,888 nodes / 1,452 elements (${dofs} DOFs)` },
          { param: 'Bearing Load Resultant', val: '15.0 kN (+Y cosine pressure)' },
          { param: 'Direct Sparse Solver', val: `Eigen SimplicialLDLT (${solveMs})` },
        ]}
      />

      <ReportSection number="1.3" title="Stress Concentration & Verification Results">
        <p>
          Peak Von Mises stress reaches <strong>{maxVm}</strong> symmetrically along the transverse +/- 90 degree
          net-section shoulders of the pin bore, where circumferential tension peaks. Dividing this local peak by the
          nominal net-section tension yields a stress concentration factor of <strong>Ktn = {ktn}</strong>,
          consistent with classical Peterson aerospace lug curves for the modeled bore-to-width ratio.
        </p>
        <p>
          Against the 7075-T6 yield strength of 503 MPa, the bracket maintains a static yield factor of safety of{' '}
          <strong>FoS = {fos}</strong>. Figure 1.2 shows the high-resolution static stress distribution exported from
          the solver postprocessor.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 1.2"
        caption="Computed structural response and yield margin summary."
        columns={[
          { key: 'metric', header: 'Response Metric' },
          { key: 'value', header: 'CrucibleFEA Value', align: 'right', mono: true },
          { key: 'notes', header: 'Physical Location / Basis' },
        ]}
        rows={[
          { metric: 'Peak Von Mises Stress', value: maxVm, notes: 'Transverse bore tension shoulder' },
          { metric: 'Net Stress Concentration (Ktn)', value: ktn, notes: 'Peak bore stress / nominal net section' },
          { metric: 'Yield Factor of Safety (FoS)', value: fos, notes: 'Relative to 7075-T6 Sy = 503 MPa' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/lug_bracket/simulations/lug_bracket_stress.png"
          alt="Static Von Mises stress distribution on the 3D T10 aerospace lug bracket"
          figureNumber="Figure 1.2"
          caption="Static publication stress rendering of the 7075-T6 lug bracket showing symmetric stress concentration at the bore shoulders and decay into the base flange."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/lug_bore_circumferential.png"
            alt="Pin bore circumferential stress vs cosine bearing pressure"
            figureNumber="Figure 1.3"
            caption="Circumferential bore Von Mises stress compared with the applied cosine bearing pressure distribution p(theta)."
          />
          <StaticFigure
            src="./assets/images/pub/lug_ligament_scl.png"
            alt="Net-section ligament Stress Classification Line"
            figureNumber="Figure 1.4"
            caption="Transverse net-section Stress Classification Line (SCL) with Membrane (Pm) and Bending (Pm + Pb) linearization against the 503 MPa yield allowable."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
