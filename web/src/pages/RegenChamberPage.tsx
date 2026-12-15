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
  const linerEpVm = meta?.liner_ep_vm_mpa ? `${Number(meta.liner_ep_vm_mpa).toFixed(1)} MPa` : '351.5 MPa';
  const linerEpPct = meta?.liner_ep_max_pct ? `${Number(meta.liner_ep_max_pct).toFixed(2)}%` : '2.05%';
  const linerLcf = meta?.liner_lcf_cycles ? `${Math.round(Number(meta.liner_lcf_cycles))} cycles` : '306 cycles';

  return (
    <MonographChapter
      chapterLabel="Chapter 03 · Case Study 3"
      title="Actively Cooled Rocket Thrust Chamber"
      lead="How do rocket engines avoid melting at 2,600 K? They pump freezing liquid fuel through tiny channels inside a copper-and-nickel wall. This two-metal 3D simulation checks both cooling performance and structural strength."
    >
      <StudyMetadataStrip
        cadFile="regen_chamber.step"
        driverFile="main_regen_chamber.cpp"
        meshSummary="3D T10 Bimetal Sector"
        solverSummary="3D Thermal + J2 Plasticity"
      />
      <ReportSection number="3.1" title="Why Rockets Use Two Metals">
        <p>
          No single metal can do both jobs inside a high-pressure rocket chamber: copper conducts heat away rapidly so
          the wall does not melt, but copper is too soft to hold huge chamber pressures on its own. Engineers solve this
          by bonding a copper alloy inner liner (CuCrZr) with machined cooling channels to a super-strong nickel outer
          jacket (Inconel 718).
        </p>
        <p>
          CrucibleFEA models a 90-degree quarter-section of this two-metal wall with six cooling channels (
          <code className="text-xs">regen_chamber_sector.geo</code>), sharing exact mesh nodes across the copper-nickel
          bond line ({nodes} nodes, {elems} blocks, {dofs} unknowns).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="regen_chamber.json"
          figureNumber="Figure 3.1"
          caption="Interactive 3D view of the cooled rocket wall. Blue regions show the freezing 120 K fuel channels pulling heat away from the 751.6 K hot inner wall."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="3.2" title="Simulating Flowing Gas & Freezing Fuel">
        <p>
          Instead of forcing fixed temperatures, real engines transfer heat through fast-moving fluids: scorching
          combustion gas on the inside and freezing liquid methane/oxygen flowing through the cooling channels.
          CrucibleFEA models both convective boundaries directly on the 3D channel surfaces:
        </p>
        <MathBlock
          tex={String.raw`-k\,\nabla T \cdot \mathbf{n} = h_{\text{gas}}(T - T_{\text{gas}}) \;\text{on } \Gamma_g, \qquad -k\,\nabla T \cdot \mathbf{n} = h_{\text{cool}}(T - T_{\text{cool}}) \;\text{on } \Gamma_c`}
          eqNumber="3.1"
          caption="Heat transfer equations for hot combustion gas (2,600 K) entering the wall and cryogenic fuel (120 K) carrying it away."
        />
        <p>
          Once the temperature map is solved, the simulator adds 10 MPa of chamber pressure pushing outward and 15 MPa
          of fuel pressure inside the cooling channels.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 3.1"
        caption="Two-metal material properties and cooling/pressure conditions."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Inner Liner (CuCrZr Copper)', val: 'High heat flow (k = 320 W/mK), Stiffness = 128 GPa' },
          { param: 'Outer Jacket (Inconel 718)', val: 'High strength (Sy = 1,035 MPa), k = 11.4 W/mK' },
          { param: 'Hot Combustion Side', val: '2,600 K gas, 10 MPa pressure' },
          { param: 'Cryogenic Fuel Channels', val: '120 K (-153 C) coolant, 15 MPa pressure' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="3.3" title="Cooling Performance & Structural Margin">
        <MarginNote label="J2 Plasticity">
          CuCrZr liner yields at 340 MPa; elastic-plastic return mapping caps stress at {linerEpVm} with {linerEpPct} equivalent plastic strain.
        </MarginNote>
        <p>
          Summing all heat entering the hot wall gives <strong>{qIn}</strong>, which matches the heat leaving into the
          cooling channels to within <strong>{balErr}</strong> (confirming complete energy conservation). Peak copper
          temperature stays at <strong>{tLiner}</strong> (478 C), safely below copper softening limits, while the
          outer nickel jacket peaks at <strong>{tJacket}</strong>.
        </p>
        <p>
          Linear elastic analysis predicts <strong>{linerVm}</strong> in the thin copper ribs, exceeding the 340 MPa
          yield strength of CuCrZr. Running CrucibleFEA's 3D J2 radial-return elasto-plastic solver shows that plastic
          yielding relaxes the rib stress to <strong>{linerEpVm}</strong> with <strong>{linerEpPct}</strong>{' '}
          equivalent plastic strain (giving a Coffin-Manson low-cycle fatigue life of <strong>{linerLcf}</strong>),
          while the structural nickel outer jacket stays safely elastic at <strong>{jacketVm}</strong> (Factor of
          Safety <strong>{fosJacket}x</strong>).
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 3.2"
        caption="Heat conservation, J2 elasto-plastic liner response, and outer jacket structural margin."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Total Heat Entering Wall', value: qIn, notes: 'Heat absorbed from hot combustion gas' },
          { metric: 'Energy Balance Error', value: balErr, notes: '100% of incoming heat is captured by coolant' },
          { metric: 'Peak Copper / Jacket Temp', value: `${tLiner} / ${tJacket}`, notes: 'Copper stays safely below softening temperature' },
          { metric: 'Copper Liner Elastic / J2 Stress', value: `${linerVm} / ${linerEpVm}`, notes: 'J2 radial-return plasticity caps rib stress' },
          { metric: 'Liner Plastic Strain / LCF Life', value: `${linerEpPct} / ${linerLcf}`, notes: 'Coffin-Manson low-cycle thermal fatigue estimate' },
          { metric: 'Nickel Jacket Stress / Safety', value: `${jacketVm} / ${fosJacket}x`, notes: 'Outer shell remains elastic under full pressure' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/regen_contour_fields.png"
          alt="3D isometric temperature and coupled Von Mises stress contours on the regen-cooled rocket chamber sector"
          figureNumber="Figure 3.2"
          caption="3D isometric contours of sector temperature (111 K to 752 K) and coupled thermoelastic Von Mises stress."
        />
        <StaticFigure
          src="./assets/images/pub/regen_cross_section.png"
          alt="Regeneratively cooled rocket chamber sector temperature and Von Mises cross-section"
          figureNumber="Figure 3.3"
          caption="Mid-plane sector cross-section showing hot-gas liner heating (752 K) and cooling-channel thermal relief."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/regen_radial_paths.png"
            alt="Radial temperature and stress paths through rib centerline vs channel centerline"
            figureNumber="Figure 3.4"
            caption="Through-wall thermal and stress gradients along the copper rib centerline versus the coolant channel centerline."
          />
          <StaticFigure
            src="./assets/images/pub/regen_lcf_coffin_manson.png"
            alt="CuCrZr Coffin-Manson low-cycle fatigue life curve and sector heat balance"
            figureNumber="Figure 3.5"
            caption="Coffin-Manson low-cycle fatigue life estimate (~306 firing cycles at 2.05% plastic strain) and 36.12 kW heat balance."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
