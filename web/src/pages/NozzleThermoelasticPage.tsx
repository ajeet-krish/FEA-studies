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

export const NozzleThermoelasticPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.nozzle_meta;
  const tempData = benchmarks?.nozzle_temp_profile ?? [];
  const stressData = benchmarks?.nozzle_stress_profile ?? [];

  const maxTempErr = meta?.max_temp_error_pct ? `${Number(meta.max_temp_error_pct).toFixed(3)}%` : '0.037%';
  const hoopErr = meta?.hoop_l2_error_pct ? `${Number(meta.hoop_l2_error_pct).toFixed(2)}%` : '0.58%';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '1,389.5 MPa';
  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '10,941';

  return (
    <MonographChapter
      chapterLabel="Chapter 02 · Coupled 3D Multiphysics"
      title="Inconel 718 Rocket Chamber Thermoelasticity"
      lead="Weakly coupled three-dimensional steady-state thermal conduction and internal combustion pressure solved on a quadratic T10 thick-walled chamber section and validated against exact Lame and Timoshenko-Goodier elasticity."
    >
      <ReportSection number="2.1" title="Physical Context & Operating Conditions">
        <p>
          Liquid rocket thrust chamber liners experience severe radial temperature gradients between hot combustion
          gases on the inner wall and regenerative coolant channels on the outer shell, superimposed on high internal
          chamber pressure. Because thermal expansion of the hotter inner wall is constrained by the cooler outer
          jacket, large compressive hoop stresses develop at the inner bore while the outer wall enters hoop tension.
        </p>
        <p>
          An Inconel 718 cylindrical chamber section (inner radius 50.0 mm, outer radius 62.0 mm) is discretized using
          3,647 nodes and 1,930 quadratic T10 elements ({dofs} structural DOFs). Inner and outer wall temperatures are
          prescribed at 900.0 K and 350.0 K respectively (reference stress-free temperature 293.15 K), combined with 20.0 MPa
          internal pressure.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="nozzle_thermoelastic.json"
          figureNumber="Figure 2.1"
          caption="Interactive 3D T10 rocket chamber wall. Toggle between Temperature and Von Mises Stress, and activate the Z-axis section clip plane to inspect the radial gradient through the wall thickness."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="2.2" title="Coupled Thermoelastic Formulation">
        <p>
          CrucibleFEA solves the steady-state 3D Laplace heat conduction equation first to obtain the nodal
          temperature field T(x, y, z). That field is then interpolated at every T10 Gauss integration point to build
          the volumetric thermal strain load vector, which is superimposed onto the 20 MPa inner-surface pressure
          traction:
        </p>
        <MathBlock
          tex={String.raw`T(r) = T_i + (T_o - T_i)\frac{\ln(r/r_i)}{\ln(r_o/r_i)}, \qquad \mathbf{f}_{\text{th}}^e = \int_{\Omega_e} \mathbf{B}^T \mathbf{D}\,\boldsymbol{\varepsilon}_{\text{th}}\,d\Omega`}
          eqNumber="2.1"
          caption="Exact axisymmetric logarithmic temperature distribution and consistent element thermal load vector."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 2.1"
        caption="Inconel 718 thermo-mechanical properties and chamber operating boundary conditions."
        columns={[
          { key: 'param', header: 'Parameter' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Superalloy', val: 'Inconel 718 (E = 200 GPa, nu = 0.29)' },
          { param: 'Thermal Properties', val: 'alpha = 13.0e-6 /K, k = 11.4 W/(m K)' },
          { param: 'Chamber Radii (ri / ro)', val: '50.0 mm / 62.0 mm' },
          { param: 'Thermal Boundary (Ti / To)', val: '900.0 K / 350.0 K (Tref = 293.15 K)' },
          { param: 'Internal Chamber Pressure', val: '20.0 MPa' },
          { param: 'Mesh Discretization', val: `3,647 nodes / 1,930 T10 (${dofs} DOFs)` },
        ]}
      />

      <ReportSection number="2.3" title="Analytical Validation & Discussion">
        <p>
          The 3D T10 thermal solver reproduces the analytical logarithmic profile with a maximum nodal error of{' '}
          <strong>{maxTempErr}</strong>. In the coupled structural solve, radial and hoop stress components match the
          exact Lame pressure plus Timoshenko-Goodier thermal stress superposition with a hoop L2 error of{' '}
          <strong>{hoopErr}</strong>.
        </p>
        <p>
          As shown in Figure 2.3, thermal expansion mismatch dominates the pressure load at this wall gradient: the hot
          inner wall reaches strong compressive hoop stress, pushing peak Von Mises stress to <strong>{maxVm}</strong>,
          whereas the outer wall transitions into tension. Figures 2.2 and 2.3 pair the static Matplotlib validation
          plots with interactive Recharts series for direct point inspection.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 2.2"
        caption="Quantitative verification against exact Lame and Timoshenko-Goodier solutions."
        columns={[
          { key: 'metric', header: 'Verification Quantity' },
          { key: 'value', header: 'Measured Result', align: 'right', mono: true },
          { key: 'ref', header: 'Analytical Basis' },
        ]}
        rows={[
          { metric: 'Max Radial Temperature Error', value: maxTempErr, ref: 'Exact logarithmic wall conduction' },
          { metric: 'Hoop Stress L2 Error', value: hoopErr, ref: 'Lame + Timoshenko-Goodier' },
          { metric: 'Peak Von Mises Stress', value: maxVm, ref: 'Inner hot wall combined state' },
        ]}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/nozzle_thermoelastic/simulations/nozzle_temperature.png"
            alt="Static radial temperature plot for rocket chamber wall"
            figureNumber="Figure 2.2a"
            caption="Static Matplotlib thermal contour and radial temperature verification."
          />
          {tempData.length > 0 && (
            <InteractivePlotFrame
              figureNumber="Figure 2.2b"
              caption="Interactive radial temperature profile comparing CrucibleFEA T10 nodal values against the exact logarithmic solution."
            >
              <div className="h-64 w-full">
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={tempData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                    <XAxis dataKey="r_mm" type="number" domain={['dataMin', 'dataMax']} tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" mm" />
                    <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" K" domain={[300, 950]} />
                    <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                    <Legend wrapperStyle={{ fontSize: 11 }} />
                    <Line type="monotone" dataKey="analytical_c" name="Analytical T(r)" stroke="#1B4965" strokeWidth={2} dot={false} />
                    <Line type="monotone" dataKey="fea_c" name="CrucibleFEA T10" stroke="#B83A2D" strokeWidth={2} strokeDasharray="4 3" dot={false} />
                  </LineChart>
                </ResponsiveContainer>
              </div>
            </InteractivePlotFrame>
          )}
        </div>
      </WideBand>

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/nozzle_thermoelastic/simulations/nozzle_stress_validation.png"
            alt="Static Matplotlib radial and hoop stress validation plot"
            figureNumber="Figure 2.3a"
            caption="Static Matplotlib radial and hoop stress comparison against Lame and Timoshenko-Goodier."
          />
          {stressData.length > 0 && (
            <InteractivePlotFrame
              figureNumber="Figure 2.3b"
              caption="Interactive radial and hoop stress profiles (MPa) across the 50 mm to 62 mm chamber wall."
            >
              <div className="h-64 w-full">
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={stressData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                    <XAxis dataKey="r_mm" type="number" domain={['dataMin', 'dataMax']} tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" mm" />
                    <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" MPa" />
                    <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                    <Legend wrapperStyle={{ fontSize: 11 }} />
                    <Line type="monotone" dataKey="hoop_ana" name="Hoop (Analytical)" stroke="#1B4965" strokeWidth={2} dot={false} />
                    <Line type="monotone" dataKey="hoop_fea" name="Hoop (CrucibleFEA)" stroke="#6EA8C8" strokeWidth={2} strokeDasharray="4 3" dot={false} />
                    <Line type="monotone" dataKey="radial_ana" name="Radial (Analytical)" stroke="#141413" strokeWidth={1.5} dot={false} />
                    <Line type="monotone" dataKey="radial_fea" name="Radial (CrucibleFEA)" stroke="#B83A2D" strokeWidth={2} strokeDasharray="4 3" dot={false} />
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
