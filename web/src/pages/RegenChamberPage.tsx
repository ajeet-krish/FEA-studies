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

export const RegenChamberPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.regen_chamber;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '30,906';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '10,302';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '5,709';
  const tLiner = meta?.T_liner_max_k ? `${Number(meta.T_liner_max_k).toFixed(1)} K` : '751.6 K';
  const tJacket = meta?.T_jacket_max_k ? `${Number(meta.T_jacket_max_k).toFixed(1)} K` : '521.5 K';
  const qIn = meta?.heat_in_w ? `${Number(meta.heat_in_w).toLocaleString(undefined, { maximumFractionDigits: 1 })} W` : '36,121.8 W';
  const balErr = meta?.heat_balance_err_pct !== undefined ? `${Number(meta.heat_balance_err_pct).toFixed(2)}%` : '0.00%';
  const linerVm = meta?.liner_max_vm_mpa ? `${Number(meta.liner_max_vm_mpa).toFixed(1)} MPa` : '849.0 MPa';
  const jacketVm = meta?.jacket_max_vm_mpa ? `${Number(meta.jacket_max_vm_mpa).toFixed(1)} MPa` : '817.4 MPa';
  const fosJacket = meta?.fos_jacket ? Number(meta.fos_jacket).toFixed(2) : '1.27';

  return (
    <MonographChapter
      chapterLabel="Chapter 03 · Coupled Bimetallic 3D Multiphysics"
      title="Regeneratively Cooled Rocket Chamber Sector"
      lead="Conformal bimetallic CuCrZr liner and Inconel 718 closeout jacket with milled cryogenic coolant channels solved using 3D quadratic T10 coupled thermoelasticity."
    >
      <ReportSection number="3.1" title="Bimetallic Thrust Chamber Architecture">
        <p>
          Modern regeneratively cooled liquid rocket thrust chambers pair a high-conductivity copper alloy inner liner
          (CuCrZr) with a high-strength nickel superalloy structural closeout jacket (Inconel 718). Cryogenic propellant
          flowing through rectangular channels milled into the copper liner extracts intense combustion heat flux while
          the closeout jacket carries hoop pressure loads.
        </p>
        <p>
          A quarter-symmetry 3D sector with six coolant channels is modeled in OpenCASCADE (
          <code className="text-xs">regen_chamber_sector.geo</code>) using conformal{' '}
          <code className="text-xs">BooleanFragments</code> across the CuCrZr-Inconel interface and meshed into{' '}
          {nodes} nodes and {elems} quadratic T10 elements ({dofs} active DOFs).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="regen_chamber.json"
          figureNumber="Figure 3.1"
          caption="Interactive 3D bimetallic regen-cooled chamber sector. Inspect the thermal gradient from the 751.6 K hot-gas wall into the 120 K cryogenic coolant channels, or switch to Von Mises stress."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="3.2" title="Convective Robin & Pressure Formulation">
        <p>
          Unlike prescribed-temperature wall models, real thrust chamber walls are governed by convective heat transfer
          coefficients on both the hot-gas liner and the cryogenic coolant channel walls. CrucibleFEA assembles Robin
          convection matrices and surface pressure tractions directly over curved T6 boundary faces:
        </p>
        <MathBlock
          tex={String.raw`-k\,\nabla T \cdot \mathbf{n} = h_{\text{gas}}(T - T_{\text{gas}}) \;\text{on } \Gamma_g, \qquad -k\,\nabla T \cdot \mathbf{n} = h_{\text{cool}}(T - T_{\text{cool}}) \;\text{on } \Gamma_c`}
          eqNumber="3.1"
          caption="Robin convective boundary conditions on hot-gas (h_g = 12 kW/m^2 K, T_g = 2600 K) and cryogenic coolant channels (h_c = 65 kW/m^2 K, T_c = 120 K)."
        />
        <p>
          Following the steady-state 3D thermal solve, volumetric thermal expansion is coupled with 10 MPa internal
          chamber pressure on the inner wall and 15 MPa coolant pressure inside the six channels under quarter-symmetry
          normal constraints.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 3.1"
        caption="Bimetallic material properties and convective/pressure boundary specifications."
        columns={[
          { key: 'param', header: 'Parameter' },
          { key: 'val', header: 'Specification', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Inner Liner (CuCrZr)', val: 'E = 128 GPa, k = 320 W/(m K), alpha = 17.0e-6 /K' },
          { param: 'Closeout Jacket (Inconel 718)', val: 'E = 205 GPa, k = 11.4 W/(m K), alpha = 13.0e-6 /K' },
          { param: 'Hot-Gas Convection', val: 'h = 12,000 W/(m^2 K), T_aw = 2,600 K, p = 10 MPa' },
          { param: 'Cryogenic Coolant Channels', val: 'h = 65,000 W/(m^2 K), T_c = 120 K, p = 15 MPa' },
          { param: 'Mesh Discretization', val: `${nodes} nodes / ${elems} T10 (${dofs} DOFs)` },
        ]}
      />

      <ReportSection number="3.3" title="Energy Conservation & Thermoelastic Response">
        <p>
          Integrating convective heat flux over all 404 hot-gas faces yields <strong>{qIn}</strong> entering the liner,
          matching the heat rejected into the 784 coolant channel faces and outer wall to within{' '}
          <strong>{balErr}</strong>. Peak CuCrZr liner temperature reaches <strong>{tLiner}</strong>, safely below
          copper recrystallization limits, while the Inconel 718 jacket peaks at <strong>{tJacket}</strong>.
        </p>
        <p>
          Constrained thermal expansion in the hot-gas rib generates an elastic-equivalent Von Mises peak of{' '}
          <strong>{linerVm}</strong> in the CuCrZr liner (typical of low-cycle thermal ratcheting zones in reusable
          chambers), while the structural Inconel 718 closeout jacket remains elastic at <strong>{jacketVm}</strong>{' '}
          (factor of safety <strong>{fosJacket}</strong>).
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 3.2"
        caption="Thermal energy balance and per-material structural stress summary."
        columns={[
          { key: 'metric', header: 'Engineering KPI' },
          { key: 'value', header: 'CrucibleFEA Value', align: 'right', mono: true },
          { key: 'notes', header: 'Physical Interpretation' },
        ]}
        rows={[
          { metric: 'Hot-Gas Heat Input', value: qIn, notes: 'Integrated over inner liner wall' },
          { metric: 'Global Energy Balance Error', value: balErr, notes: '|Q_in - Q_out| / Q_in' },
          { metric: 'Peak Liner / Jacket Temp', value: `${tLiner} / ${tJacket}`, notes: 'CuCrZr well below melting limit' },
          { metric: 'CuCrZr Liner Peak Von Mises', value: linerVm, notes: 'Hot-gas rib thermal compression' },
          { metric: 'Inconel Jacket Peak Von Mises', value: jacketVm, notes: `Structural FoS = ${fosJacket} (Sy = 1,035 MPa)` },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/regen_cross_section.png"
          alt="2D axial cross-section slice of temperature and Von Mises stress"
          figureNumber="Figure 3.2"
          caption="Mid-plane axial cross-section extracted from the 3D T10 mesh showing (a) cooling channel thermal gradients and (b) localized hot-wall rib stress."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/regen_radial_paths.png"
            alt="Radial path plots through cooling rib and channel wall"
            figureNumber="Figure 3.3"
            caption="Through-wall radial temperature and Von Mises stress profiles along the cooling rib centerline versus the channel floor."
          />
          <StaticFigure
            src="./assets/images/pub/regen_margin_balance.png"
            alt="CuCrZr liner vs Inconel jacket margin and thermal power balance"
            figureNumber="Figure 3.4"
            caption="Material yield comparison (CuCrZr liner vs. Inconel 718 closeout jacket) and steady-state convective power balance."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
