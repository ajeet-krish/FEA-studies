import React from 'react';
import {
  CartesianGrid,
  Legend,
  Line,
  LineChart,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  InteractivePlotFrame,
  MonographChapter,
  ReportSection,
  StaticFigure,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

export const NonlinearPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const ldData = benchmarks?.nonlinear_load_disp ?? [];

  return (
    <MonographChapter
      chapterLabel="Chapter 04 · Large-Deformation Mechanics"
      title="Geometric Nonlinearity (Total Lagrangian)"
      lead="Finite-strain cantilever bending solved via Green-Lagrange strain kinematics, Second Piola-Kirchhoff stress, and incremental Newton-Raphson tangent equilibrium."
    >
      <ReportSection number="4.1" title="Breakdown of Small-Strain Linearity">
        <p>
          Infinitesimal elasticity assumes displacements remain small enough that equilibrium can be written on the
          undeformed geometry. When a compliant elastomer cantilever (L = 1.0 m, H = 0.05 m, E = 10 MPa) deflects
          more than 20% of its span, linear kinematics predicts pure vertical motion with zero axial contraction,
          violating arc-length conservation and missing geometric membrane stiffening.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="nonlinear.json"
          figureNumber="Figure 4.1"
          caption="Interactive Total Lagrangian large-deflection cantilever. Toggle Ref in the lower instrument bar to compare the deformed configuration against the undeformed reference mesh."
          defaultField="displacement"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="4.2" title="Total Lagrangian & Tangent Formulation">
        <p>
          CrucibleFEA formulates equilibrium in the reference configuration using the Green-Lagrange strain tensor E
          and work-conjugate Second Piola-Kirchhoff stress S. At each of 6 incremental load steps, the Newton-Raphson
          loop assembles the tangent stiffness combining material stiffness and geometric initial-stress stiffness:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{E} = \frac{1}{2}\left(\mathbf{F}^T\mathbf{F} - \mathbf{I}\right), \qquad \mathbf{K}_T = \mathbf{K}_{\text{mat}}(\mathbf{u}) + \mathbf{K}_\sigma(\mathbf{S})`}
          eqNumber="4.1"
          caption="Total Lagrangian Green-Lagrange strain measure and consistent tangent stiffness operator."
        />
      </ReportSection>

      <ReportSection number="4.3" title="Load-Deflection & Axial Foreshortening">
        <p>
          Newton-Raphson equilibrium converges to a final relative residual of 1.47e-7. At full load, vertical tip
          deflection reaches 0.210 m (stiffened slightly below the linear 0.213 m prediction), while the tip pulls
          inward by -0.0270 m along the beam axis due to geometric foreshortening.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 4.1"
        caption="Comparison between single-step linear elasticity and 6-increment Total Lagrangian solution."
        columns={[
          { key: 'metric', header: 'Response Quantity' },
          { key: 'lin', header: 'Linear Elastic', align: 'right', mono: true },
          { key: 'nl', header: 'Total Lagrangian', align: 'right', mono: true },
        ]}
        rows={[
          { metric: 'Tip Vertical Deflection |uy|', lin: '0.213 m', nl: '0.210 m' },
          { metric: 'Tip Axial Foreshortening ux', lin: '0.000 m', nl: '-0.0270 m' },
          { metric: 'Peak Von Mises Stress', lin: '0.73 MPa', nl: '0.72 MPa' },
          { metric: 'Final Relative Residual', lin: 'Direct', nl: '1.47e-7 (converged)' },
        ]}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/nonlinear/simulations/nonlinear_deformed.png"
            alt="Static Matplotlib deformed configuration of nonlinear cantilever"
            figureNumber="Figure 4.2a"
            caption="Static Matplotlib deformed mesh comparison showing axial foreshortening."
          />
          {ldData.length > 0 && (
            <InteractivePlotFrame
              figureNumber="Figure 4.2b"
              caption="Interactive load-fraction curves for linear |uy|, nonlinear |uy|, and axial foreshortening ux."
            >
              <div className="h-64 w-full">
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={ldData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                    <XAxis dataKey="load_pct" tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit="%" />
                    <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" m" />
                    <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                    <Legend wrapperStyle={{ fontSize: 11 }} />
                    <Line type="monotone" dataKey="linear_uy" name="Linear |uy|" stroke="#837E75" strokeWidth={2} strokeDasharray="4 3" />
                    <Line type="monotone" dataKey="nonlinear_uy" name="Nonlinear |uy|" stroke="#1B4965" strokeWidth={2} />
                    <Line type="monotone" dataKey="nonlinear_ux" name="Nonlinear ux" stroke="#B83A2D" strokeWidth={2} />
                  </LineChart>
                </ResponsiveContainer>
              </div>
            </InteractivePlotFrame>
          )}
        </div>
      </WideBand>
    </MonographChapter>
  );
};
