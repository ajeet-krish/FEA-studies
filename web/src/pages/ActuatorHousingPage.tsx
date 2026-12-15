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

export const ActuatorHousingPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.actuator_housing;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '90,057';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '30,019';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '16,046';
  const tMin = meta?.T_min_c ? `${Number(meta.T_min_c).toFixed(1)} C` : '74.2 C';
  const tMax = meta?.T_max_c ? `${Number(meta.T_max_c).toFixed(1)} C` : '77.0 C';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '196.3 MPa';
  const fos = meta?.fos ? Number(meta.fos).toFixed(2) : '2.56';
  const ovalUm = meta?.bearing_ovalization_um ? `${Number(meta.bearing_ovalization_um).toFixed(1)} um` : '88.1 um';

  return (
    <MonographChapter
      chapterLabel="Chapter 05 · Robotics & Mechatronic Hardware"
      title="Humanoid / Quadruped Actuator Output Housing"
      lead="Coupled 3D thermo-mechanical analysis of a weight-relieved 7075-T6 robotic joint housing carrying 85 W frameless stator waste heat, 4.5 kN shock bearing load, and 120 N m peak reaction torque."
    >
      <ReportSection number="5.1" title="Actuator Packaging & Multi-Physics Loading">
        <p>
          High-torque-density quasi-direct-drive actuators for humanoid and quadruped joints integrate a frameless BLDC
          stator, a cycloidal or harmonic reducer, and a precision output cross-roller bearing into a single thin-walled
          7075-T6 housing. Under dynamic foot-impact shocks, engineers must verify both structural yield margin and
          radial bearing-seat distortion to prevent premature brinelling or binding.
        </p>
        <p>
          The machined housing (<code className="text-xs">actuator_housing.geo</code>) incorporates 12 external cooling
          fins, six front bulkhead lightening pockets, a rear six-bolt mounting flange, and a precision front bearing
          boss, discretized with {nodes} nodes and {elems} quadratic T10 elements ({dofs} DOFs).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="actuator_housing.json"
          figureNumber="Figure 5.1"
          caption="Interactive 3D 7075-T6 actuator housing under combined 85 W stator heat, 4.5 kN radial bearing pressure, and 120 N m reaction torque. Toggle between Von Mises stress, displacement, and temperature."
          defaultField="von_mises"
          defaultColormap="turbo"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="5.2" title="Bearing Traction & Bore Ovalization Metric">
        <p>
          Thermal dissipation of 85 W from the stator winding bore is balanced by natural/forced convection over the 12
          outer fins (45 W/m^2 K) and conductive sinking into the limb chassis flange (180 W/m^2 K). The resulting
          temperature field is coupled with a cosine radial bearing pressure distribution and a uniform tangential
          stator reaction shear traction:
        </p>
        <MathBlock
          tex={String.raw`\tau_\theta = \frac{T_{\text{peak}}}{r_s A_s}, \qquad \Delta D_{\text{oval}} = 2\left(\max_{\Gamma_b} u_r - \min_{\Gamma_b} u_r\right), \qquad u_r = \frac{u_x x + u_y y}{r}`}
          eqNumber="5.1"
          caption="Stator reaction shear traction and peak-to-valley bearing-bore diametral ovalization."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 5.1"
        caption="7075-T6 housing properties and combined thermo-mechanical boundary conditions."
        columns={[
          { key: 'param', header: 'Parameter' },
          { key: 'val', header: 'Specification', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Housing Alloy', val: 'Aluminum 7075-T6 (E = 71.7 GPa, Sy = 503 MPa)' },
          { param: 'Stator Waste Heat', val: '85.0 W uniform flux on stator bore (r = 44 mm)' },
          { param: 'Cooling Boundaries', val: 'Fin conv. 45 W/(m^2 K), Flange sink 180 W/(m^2 K)' },
          { param: 'Shock Bearing Load', val: '4.5 kN cosine radial pressure on bearing seat (r = 26 mm)' },
          { param: 'Peak Reaction Torque', val: '120.0 N m tangential traction on stator bore' },
          { param: 'Mesh Discretization', val: `${nodes} nodes / ${elems} T10 (${dofs} DOFs)` },
        ]}
      />

      <ReportSection number="5.3" title="Thermal Derating, Yield Margin & Bore Ovalization">
        <p>
          Under continuous 85 W stator dissipation, the housing stabilizes between <strong>{tMin}</strong> and{' '}
          <strong>{tMax}</strong>, maintaining healthy thermal headroom below typical 105 C neodymium magnet and winding
          derating thresholds. Peak Von Mises stress reaches <strong>{maxVm}</strong> around the front bearing boss and
          bulkhead lightening ligaments, yielding a factor of safety of <strong>{fos}</strong>.
        </p>
        <p>
          Diametral bearing-bore ovalization under the 4.5 kN shock load measures <strong>{ovalUm}</strong>, providing a
          direct quantitative check against cross-roller bearing radial preload tolerances.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 5.2"
        caption="Computed robotics actuator thermal, structural, and bearing-seat KPIs."
        columns={[
          { key: 'metric', header: 'Engineering KPI' },
          { key: 'value', header: 'CrucibleFEA Value', align: 'right', mono: true },
          { key: 'notes', header: 'Design Check' },
        ]}
        rows={[
          { metric: 'Housing Operating Temp', value: `${tMin} to ${tMax}`, notes: 'Below 105 C motor derating limit' },
          { metric: 'Peak Von Mises Stress', value: maxVm, notes: 'Combined shock, torque, and thermal strain' },
          { metric: 'Yield Factor of Safety', value: fos, notes: 'Relative to 7075-T6 Sy = 503 MPa' },
          { metric: 'Bearing-Bore Ovalization', value: ovalUm, notes: 'Peak-to-valley diametral distortion at r = 26 mm' },
        ]}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-12">
          <div className="lg:col-span-5">
            <StaticFigure
              src="./assets/images/pub/actuator_bore_ovalization.png"
              alt="Bearing bore radial ovalization polar plot"
              figureNumber="Figure 5.2"
              caption="Polar radial deflection around the bearing bore showing 88.07 um peak-to-peak ovalization."
            />
          </div>
          <div className="lg:col-span-7">
            <StaticFigure
              src="./assets/images/pub/actuator_cross_section.png"
              alt="Mid-plane thermal and Von Mises stress cross-section"
              figureNumber="Figure 5.3"
              caption="Mid-plane cross-section slice showing (a) 85 W stator heat distribution and (b) combined radial + torque Von Mises stress."
            />
          </div>
        </div>
      </WideBand>
    </MonographChapter>
  );
};
