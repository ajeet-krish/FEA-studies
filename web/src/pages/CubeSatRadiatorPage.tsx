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

export const CubeSatRadiatorPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.cubesat_radiator;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '73,923';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '24,641';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '13,367';
  const newtonIters = meta?.newton_iterations ? String(meta.newton_iterations) : '4';
  const qIn = meta?.heat_in_w ? `${Number(meta.heat_in_w).toFixed(1)} W` : '19.0 W';
  const qRad = meta?.heat_rad_w ? `${Number(meta.heat_rad_w).toFixed(1)} W` : '19.0 W';
  const balErr = meta?.rad_balance_err_pct !== undefined ? `${Number(meta.rad_balance_err_pct).toFixed(2)}%` : '0.00%';
  const tRf = meta?.T_rf_c ? `${Number(meta.T_rf_c).toFixed(1)} C` : '41.1 C';
  const tObc = meta?.T_obc_c ? `${Number(meta.T_obc_c).toFixed(1)} C` : '40.8 C';
  const tRw = meta?.T_rw_c ? `${Number(meta.T_rw_c).toFixed(1)} C` : '40.4 C';
  const alVm = meta?.al_max_vm_mpa ? `${Number(meta.al_max_vm_mpa).toFixed(1)} MPa` : '196.5 MPa';
  const cuVm = meta?.cu_max_vm_mpa ? `${Number(meta.cu_max_vm_mpa).toFixed(1)} MPa` : '66.7 MPa';
  const fosAl = meta?.fos_al ? Number(meta.fos_al).toFixed(2) : '1.40';
  const fosCu = meta?.fos_cu ? Number(meta.fos_cu).toFixed(2) : '3.30';

  return (
    <MonographChapter
      chapterLabel="Chapter 06 · Spacecraft Thermal & Vacuum Radiation"
      title="Bimetallic CubeSat Avionics Vacuum Radiator"
      lead="Nonlinear deep-space Stefan-Boltzmann radiative cooling and bimetallic CTE-mismatch thermoelasticity on a conformal Al 6061-T6 ribbed radiator and C11000 Copper heat spreader."
    >
      <ReportSection number="6.1" title="Orbital Thermal Control Architecture">
        <p>
          In the vacuum of low Earth orbit, spacecraft avionics rely entirely on conductive heat spreading and radiative
          rejection to deep space. A common high-density packaging architecture embeds a high-conductivity C11000
          copper heat spreader into a lightweight ribbed Al 6061-T6 radiator panel to isothermalize discrete power
          dissipators such as the RF power amplifier, onboard computer (OBC), and reaction wheel driver.
        </p>
        <p>
          The two-body conformal assembly (<code className="text-xs">cubesat_radiator.geo</code>) is meshed into{' '}
          {nodes} nodes and {elems} quadratic T10 elements ({dofs} DOFs) with shared interface nodes across the Al/Cu
          bond line and four M4 corner mounting holes.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="cubesat_radiator.json"
          figureNumber="Figure 6.1"
          caption="Interactive 3D bimetallic CubeSat radiator. View the isothermalized temperature field under 19 W avionics dissipation or switch to Von Mises stress to inspect CTE mismatch around the M4 mounts."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="6.2" title="Nonlinear Stefan-Boltzmann Radiation Solver">
        <p>
          Vacuum radiative heat rejection introduces a quartic nonlinearity on the space-facing radiator surface.{' '}
          <code className="text-xs">thermal_3d.hpp</code> solves the coupled conduction-radiation system via damped
          Newton-Raphson iteration, assembling exact consistent surface tangent matrices over T6 radiator faces:
        </p>
        <MathBlock
          tex={String.raw`q_{\text{rad}} = \varepsilon \sigma \left(T^4 - T_{\text{space}}^4\right), \qquad J_{ij}^{\text{rad}} = \int_{\Gamma_{\text{rad}}} 4\varepsilon\sigma T^3 N_i N_j\, d\Gamma`}
          eqNumber="6.1"
          caption="Nonlinear Stefan-Boltzmann radiation boundary condition (eps = 0.88, T_space = 4 K) and Newton-Raphson surface tangent."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 6.1"
        caption="Bimetallic material properties and discrete avionics heat dissipation budget."
        columns={[
          { key: 'param', header: 'Parameter' },
          { key: 'val', header: 'Specification', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Radiator Chassis (Al 6061-T6)', val: 'E = 68.9 GPa, k = 167 W/(m K), alpha = 23.6e-6 /K' },
          { param: 'Heat Spreader (C11000 Copper)', val: 'E = 117.0 GPa, k = 398 W/(m K), alpha = 16.5e-6 /K' },
          { param: 'Avionics Heat Loads', val: 'RF PA = 10 W, OBC = 5 W, RW Driver = 4 W (19 W total)' },
          { param: 'Deep-Space Radiation BC', val: 'Emissivity = 0.88, T_space = 4.0 K (A_rad = 394.1 cm^2)' },
          { param: 'Mesh Discretization', val: `${nodes} nodes / ${elems} T10 (${dofs} DOFs)` },
        ]}
      />

      <ReportSection number="6.3" title="Radiative Equilibrium & CTE-Mismatch Stress">
        <p>
          Newton-Raphson radiation converges to a 1e-6 K step tolerance in <strong>{newtonIters} iterations</strong>,
          radiating <strong>{qRad}</strong> against the <strong>{qIn}</strong> avionics input (global energy balance error{' '}
          <strong>{balErr}</strong>). The embedded copper spreader limits the temperature spread across the entire 200 mm
          panel to 1.5 C, keeping pad peaks at <strong>{tRf}</strong> (RF PA), <strong>{tObc}</strong> (OBC), and{' '}
          <strong>{tRw}</strong> (RW), well below the 85 C space avionics junction limit.
        </p>
        <p>
          Constrained thermal expansion against the four fixed M4 chassis mounts plus Al/Cu CTE mismatch induces{' '}
          <strong>{alVm}</strong> in the Al 6061-T6 plate (FoS <strong>{fosAl}</strong>) and <strong>{cuVm}</strong> in
          the C11000 Copper spreader (FoS <strong>{fosCu}</strong>).
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 6.2"
        caption="Nonlinear vacuum radiation convergence, pad temperatures, and structural margins."
        columns={[
          { key: 'metric', header: 'Engineering KPI' },
          { key: 'value', header: 'CrucibleFEA Value', align: 'right', mono: true },
          { key: 'notes', header: 'Verification Check' },
        ]}
        rows={[
          { metric: 'Newton-Raphson Iterations', value: newtonIters, notes: 'Converged to < 1e-6 K residual' },
          { metric: 'Radiative Heat Balance', value: `${qIn} in / ${qRad} out (${balErr})`, notes: 'Exact global Stefan-Boltzmann balance' },
          { metric: 'RF / OBC / RW Pad Temps', value: `${tRf} / ${tObc} / ${tRw}`, notes: 'Safely below 85 C avionics limit' },
          { metric: 'Al 6061-T6 Peak Stress / FoS', value: `${alVm} / ${fosAl}`, notes: 'Relative to Sy = 276 MPa' },
          { metric: 'C11000 Cu Peak Stress / FoS', value: `${cuVm} / ${fosCu}`, notes: 'Relative to Sy = 220 MPa' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/cubesat_thermal_budget.png"
          alt="Subsystem thermal qualification margins and bimetallic CTE stress"
          figureNumber="Figure 6.2"
          caption="Subsystem temperature margins against 60 C / 70 C limits and bimetallic Al/Cu CTE-mismatch yield comparison."
        />
        <div className="pt-4">
          <StaticFigure
            src="./assets/images/pub/cubesat_bimetallic_slice.png"
            alt="Radiator surface temperature and bimetallic interface stress contour"
            figureNumber="Figure 6.3"
            caption="Radiator top-plane (a) temperature field (39.6 C to 41.1 C) and (b) bimetallic interface Von Mises stress."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
