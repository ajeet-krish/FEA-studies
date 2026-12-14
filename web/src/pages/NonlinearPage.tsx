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
import { KpiGrid, SectionCard, SpecTable } from '../components/ReportPrimitives';
import { SplitStudioLayout } from '../components/SplitStudioLayout';
import { useBenchmarksData } from '../lib/useFeaData';

export const NonlinearPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const ldData = benchmarks?.nonlinear_load_disp ?? [];

  return (
    <SplitStudioLayout
      eyebrow="Multiphysics · Large Deformation"
      title="Geometric Nonlinearity (Total Lagrangian)"
      subtitle="Flexible elastomer cantilever (E = 10 MPa) under large transverse tip load solved with Green-Lagrange finite strain, Second Piola-Kirchhoff stress, and incremental Newton-Raphson tangent stiffness."
      badge="RESIDUAL 1.47e-7 · CONVERGED"
      viewport={
        <FeaViewport
          datasetFile="nonlinear.json"
          title="Total Lagrangian Cantilever · Toggle Ghost for undeformed reference"
          defaultField="displacement"
          defaultColormap="turbo"
        />
      }
      report={
        <>
          <KpiGrid
            cols={3}
            items={[
              { label: 'Nonlinear Tip |uy|', value: '0.210 m', detail: '21% of beam length', accent: 'primary' },
              { label: 'Axial Foreshortening', value: '-0.0270 m', detail: 'Zero in linear theory', accent: 'amber' },
              { label: 'Final Residual', value: '1.47e-7', detail: '6 load increments', accent: 'emerald' },
            ]}
          />

          <SectionCard
            title="Total Lagrangian Kinematics"
            subtitle="Separating material stiffness from geometric initial-stress stiffness captures membrane stiffening."
          >
            <MathBlock
              tex={String.raw`\mathbf{E} = \frac{1}{2}\left(\mathbf{F}^T\mathbf{F} - \mathbf{I}\right), \qquad \mathbf{K}_T = \mathbf{K}_{\text{mat}}(\mathbf{u}) + \mathbf{K}_\sigma(\mathbf{S})`}
              caption="Tangent stiffness combines the nonlinear strain-displacement matrix BL and geometric stress-stiffness matrix K_sigma."
            />
          </SectionCard>

          {ldData.length > 0 && (
            <SectionCard
              title="Load vs Tip Deflection & Axial Foreshortening"
              subtitle="Linear theory diverges upward and predicts zero axial contraction; Total Lagrangian tracks geometric stiffening."
            >
              <div className="h-60 w-full">
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={ldData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="var(--border-hairline)" />
                    <XAxis dataKey="load_pct" tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit="%" />
                    <YAxis tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit=" m" />
                    <Tooltip
                      contentStyle={{
                        backgroundColor: 'var(--bg-surface)',
                        borderColor: 'var(--border-hairline)',
                        fontSize: 11,
                      }}
                    />
                    <Legend wrapperStyle={{ fontSize: 11 }} />
                    <Line type="monotone" dataKey="linear_uy" name="Linear |uy|" stroke="#94A3B8" strokeWidth={2} strokeDasharray="4 3" />
                    <Line type="monotone" dataKey="nonlinear_uy" name="Nonlinear |uy|" stroke="#1D4ED8" strokeWidth={2} />
                    <Line type="monotone" dataKey="nonlinear_ux" name="Nonlinear ux" stroke="#D97706" strokeWidth={2} />
                  </LineChart>
                </ResponsiveContainer>
              </div>
            </SectionCard>
          )}

          <SpecTable
            caption="Linear Elastic vs Total Lagrangian Comparison"
            columns={[
              { key: 'metric', header: 'Metric' },
              { key: 'lin', header: 'Linear Elastic', align: 'right', mono: true },
              { key: 'nl', header: 'Total Lagrangian', align: 'right', mono: true },
            ]}
            rows={[
              { metric: 'Tip Vertical Deflection |uy|', lin: '0.213 m', nl: '0.210 m' },
              { metric: 'Tip Axial Foreshortening ux', lin: '0.000 m', nl: '-0.0270 m' },
              { metric: 'Max Von Mises Stress', lin: '0.73 MPa', nl: '0.72 MPa' },
              { metric: 'Solver Method', lin: 'Single-step Direct', nl: '6-step Newton-Raphson' },
            ]}
          />
        </>
      }
    />
  );
};
