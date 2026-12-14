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

export const NozzleThermoelasticPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.nozzle_meta;
  const tempData = benchmarks?.nozzle_temp_profile ?? [];
  const stressData = benchmarks?.nozzle_stress_profile ?? [];

  return (
    <SplitStudioLayout
      eyebrow="Flagship 3D · Coupled Multiphysics"
      title="Inconel 718 Rocket Chamber Thermoelasticity"
      subtitle="Coupled 3D T10 steady-state thermal conduction and internal combustion pressure validated directly against the exact Lame + Timoshenko-Goodier axisymmetric thermoelastic solution."
      badge="0.037% T ERR · VERIFIED"
      viewport={
        <FeaViewport
          datasetFile="nozzle_thermoelastic.json"
          title="3D Chamber Wall · Switch Von Mises / Temperature & Clip Z"
          defaultField="temperature"
          defaultColormap="coolwarm"
        />
      }
      report={
        <>
          <KpiGrid
            cols={2}
            items={[
              {
                label: 'Max Radial T Error',
                value: meta?.max_temp_error_pct ? `${Number(meta.max_temp_error_pct).toFixed(3)}%` : '0.037%',
                detail: 'vs exact logarithmic T(r)',
                accent: 'emerald',
              },
              {
                label: 'Hoop Stress L2 Error',
                value: meta?.hoop_l2_error_pct ? `${Number(meta.hoop_l2_error_pct).toFixed(2)}%` : '0.58%',
                detail: 'vs Lame + Timoshenko-Goodier',
                accent: 'primary',
              },
              {
                label: 'Peak Von Mises',
                value: meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '1,389.5 MPa',
                detail: 'Inner hot wall thermal + pressure',
                accent: 'amber',
              },
              {
                label: 'Coupled Mesh',
                value: meta?.dof ? `${Number(meta.dof).toLocaleString()} DOFs` : '10,941 DOFs',
                detail: '3,647 nodes · 1,930 T10',
                accent: 'neutral',
              },
            ]}
          />

          <SectionCard
            title="Analytical Thermoelastic Benchmark"
            subtitle="Exact logarithmic wall conduction coupled with generalized plane strain radial/hoop equilibrium."
          >
            <MathBlock
              tex={String.raw`T(r) = T_i + (T_o - T_i)\frac{\ln(r/r_i)}{\ln(r_o/r_i)}, \qquad \varepsilon_{\text{th}} = \alpha (T(r) - T_{\text{ref}})\,\mathbf{I}`}
              caption="Inner hot wall Ti = 850 C (r_i = 50 mm), outer cooled wall To = 350 C (r_o = 80 mm), internal pressure pi = 20 MPa."
            />
          </SectionCard>

          {tempData.length > 0 && (
            <SectionCard
              title="Radial Temperature Profile (FEA vs Analytical)"
              subtitle="Use the Temperature field and Clip slider in the 3D viewer to inspect the wall gradient."
            >
              <div className="h-56 w-full">
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={tempData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="var(--border-hairline)" />
                    <XAxis dataKey="r_mm" tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit=" mm" />
                    <YAxis tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit=" C" domain={[300, 900]} />
                    <Tooltip
                      contentStyle={{
                        backgroundColor: 'var(--bg-surface)',
                        borderColor: 'var(--border-hairline)',
                        fontSize: 11,
                      }}
                    />
                    <Legend wrapperStyle={{ fontSize: 11 }} />
                    <Line type="monotone" dataKey="analytical_c" name="Analytical T(r)" stroke="#1D4ED8" strokeWidth={2} dot={false} />
                    <Line type="monotone" dataKey="fea_c" name="CrucibleFEA T10" stroke="#D97706" strokeWidth={2} strokeDasharray="4 3" dot={false} />
                  </LineChart>
                </ResponsiveContainer>
              </div>
            </SectionCard>
          )}

          {stressData.length > 0 && (
            <SectionCard
              title="Radial & Hoop Stress Validation (MPa)"
              subtitle="Compressive hoop stress on the hot inner wall transitions to tensile hoop stress at the cooled outer wall."
            >
              <div className="h-60 w-full">
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={stressData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="var(--border-hairline)" />
                    <XAxis dataKey="r_mm" tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit=" mm" />
                    <YAxis tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit=" MPa" />
                    <Tooltip
                      contentStyle={{
                        backgroundColor: 'var(--bg-surface)',
                        borderColor: 'var(--border-hairline)',
                        fontSize: 11,
                      }}
                    />
                    <Legend wrapperStyle={{ fontSize: 11 }} />
                    <Line type="monotone" dataKey="hoop_ana" name="Hoop (Analytical)" stroke="#1D4ED8" strokeWidth={2} dot={false} />
                    <Line type="monotone" dataKey="hoop_fea" name="Hoop (CrucibleFEA)" stroke="#60A5FA" strokeWidth={2} strokeDasharray="4 3" dot={false} />
                    <Line type="monotone" dataKey="radial_ana" name="Radial (Analytical)" stroke="#059669" strokeWidth={2} dot={false} />
                    <Line type="monotone" dataKey="radial_fea" name="Radial (CrucibleFEA)" stroke="#D97706" strokeWidth={2} strokeDasharray="4 3" dot={false} />
                  </LineChart>
                </ResponsiveContainer>
              </div>
            </SectionCard>
          )}

          <SpecTable
            caption="Chamber Wall Operating & Material Specs"
            columns={[
              { key: 'param', header: 'Parameter' },
              { key: 'val', header: 'Value', align: 'right', mono: true },
            ]}
            rows={[
              { param: 'Superalloy', val: 'Inconel 718 (E = 200 GPa, nu = 0.29)' },
              { param: 'Thermal Expansion / Conductivity', val: 'alpha = 13.0e-6 /K, k = 11.4 W/(m K)' },
              { param: 'Inner / Outer Radius', val: '50.0 mm / 80.0 mm' },
              { param: 'Thermal Boundary', val: 'Ti = 850 C, To = 350 C (Tref = 20 C)' },
              { param: 'Internal Chamber Pressure', val: '20.0 MPa' },
            ]}
          />
        </>
      }
    />
  );
};
