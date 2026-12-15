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
      chapterLabel="Chapter 06 · Case Study 6"
      title="CubeSat Spacecraft Vacuum Cooler"
      lead="In the vacuum of space, cooling fans do not work because there is no air. This two-metal satellite radiator spreads 19 W of electronics heat using a copper plate and glows it away as infrared radiation into deep space."
    >
      <StudyMetadataStrip
        cadFile="cubesat_radiator.step"
        driverFile="main_cubesat_radiator.cpp"
        meshSummary="3D T10 Al 6061 / C11000 Cu"
        solverSummary="Newton-Raphson Radiation + Transient"
      />
      <ReportSection number="6.1" title="How Satellites Stay Cool Without Air">
        <p>
          Inside a small satellite (CubeSat), radio transmitters, flight computers, and reaction wheels generate
          concentrated heat. To prevent chips from overheating, engineers mount them onto a copper heat spreader
          recessed into a ribbed aluminum radiator panel. The copper evens out hotspots, and the aluminum panel
          radiates that heat out into 4 K (-269 C) deep space.
        </p>
        <p>
          CrucibleFEA models both bonded metals together (<code className="text-xs">cubesat_radiator.geo</code>,{' '}
          {nodes} nodes, {elems} blocks, {dofs} unknowns), including four corner bolt holes where the panel attaches to
          the satellite frame.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="cubesat_radiator.json"
          figureNumber="Figure 6.1"
          caption="Interactive 3D satellite cooler. View how evenly the copper plate spreads heat across the panel, or switch to Stress to see how thermal expansion pushes against the four corner bolts."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="6.2" title="Simulating Deep-Space Infrared Radiation">
        <p>
          Unlike simple air cooling, thermal radiation grows with temperature raised to the fourth power (the
          Stefan-Boltzmann law). Because that makes the equation nonlinear, CrucibleFEA uses a Newton-Raphson solver to
          converge on the exact equilibrium temperature in space:
        </p>
        <MathBlock
          tex={String.raw`q_{\text{rad}} = \varepsilon \sigma \left(T^4 - T_{\text{space}}^4\right), \qquad J_{ij}^{\text{rad}} = \int_{\Gamma_{\text{rad}}} 4\varepsilon\sigma T^3 N_i N_j\, d\Gamma`}
          eqNumber="6.1"
          caption="Stefan-Boltzmann radiation law into 4 K deep space and the Newton-Raphson update used to solve it."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 6.1"
        caption="Two-metal material properties and onboard electronics heat loads."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Radiator Panel (Al 6061-T6)', val: 'Lightweight shell (k = 167 W/mK, Sy = 276 MPa)' },
          { param: 'Heat Spreader (C11000 Copper)', val: 'Ultra-high heat flow (k = 398 W/mK, Sy = 220 MPa)' },
          { param: 'Onboard Electronics Heat', val: 'Radio = 10 W, Computer = 5 W, Wheel = 4 W (19 W total)' },
          { param: 'Space Environment', val: 'Vacuum radiation to 4 K (-269 C) deep space' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="6.3" title="Electronics Temperatures & Two-Metal Stress">
        <MarginNote label="LEO Eclipse">
          90-minute Low Earth Orbit transient: 55 min sunlit (40.8 C peak) followed by 35 min eclipse cooling to 8.5 C.
        </MarginNote>
        <p>
          The nonlinear radiation solver converges in just <strong>{newtonIters} iterations</strong>, radiating{' '}
          <strong>{qRad}</strong> to match the <strong>{qIn}</strong> electronics load exactly (<strong>{balErr}</strong>{' '}
          error). The copper spreader keeps all three chip pads nearly isothermal at <strong>{tRf}</strong>,{' '}
          <strong>{tObc}</strong>, and <strong>{tRw}</strong>, safely below the 85 C electronics limit.
        </p>
        <p>
          Because aluminum expands faster than copper when warm and the four corner bolts hold the panel in place,
          thermal stress reaches <strong>{alVm}</strong> in the aluminum (<strong>{fosAl}x</strong> safety margin) and{' '}
          <strong>{cuVm}</strong> in the copper spreader (<strong>{fosCu}x</strong> safety margin).
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 6.2"
        caption="Space radiation convergence, chip temperatures, and two-metal stress margins."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Radiation Solver Steps', value: `${newtonIters} iterations`, notes: 'Fast convergence on T^4 space cooling equation' },
          { metric: 'Heat Energy Balance', value: `${qIn} in / ${qRad} out (${balErr})`, notes: '100% of electronics heat is radiated to space' },
          { metric: 'Chip Pad Temperatures', value: `${tRf} / ${tObc} / ${tRw}`, notes: 'Well below the 85 C electronics limit' },
          { metric: 'Aluminum Panel Stress / Margin', value: `${alVm} / ${fosAl}x`, notes: 'Thermal expansion against fixed corner bolts' },
          { metric: 'Copper Spreader Stress / Margin', value: `${cuVm} / ${fosCu}x`, notes: 'Bimetallic bond stays safely elastic' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/cubesat_contour_fields.png"
          alt="3D isometric steady-state temperature and bimetallic Von Mises stress contours on the CubeSat radiator"
          figureNumber="Figure 6.2"
          caption="3D isometric contours of steady-state radiator temperature (39.6 C to 41.1 C) and bimetallic thermal expansion stress (196.5 MPa peak)."
        />
        <StaticFigure
          src="./assets/images/pub/cubesat_bimetallic_slice.png"
          alt="CubeSat bimetallic aluminum radiator and copper heat spreader thermal and stress maps"
          figureNumber="Figure 6.3"
          caption="Steady-state temperature distribution (39.6 C to 41.1 C) and bimetallic thermal expansion stress across the bolted plate."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/cubesat_thermal_budget.png"
            alt="CubeSat subsystem temperature budget and structural margin"
            figureNumber="Figure 6.4"
            caption="Component pad temperatures vs. 85 C electronics limit and Al/Cu bimetallic stress margins."
          />
          <StaticFigure
            src="./assets/images/pub/cubesat_orbital_transient.png"
            alt="90-minute Low Earth Orbit transient temperature history for the CubeSat radiator"
            figureNumber="Figure 6.5"
            caption="90-minute Low Earth Orbit transient temperature history across the RF amplifier, flight computer, and reaction wheel pads during 55 minutes of sunlight and 35 minutes of eclipse."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
