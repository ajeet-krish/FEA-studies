import React, { useState } from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  EditorialTabs,
  MonographChapter,
  ReportSection,
  StaticFigure,
  WideBand,
} from '../components/ReportPrimitives';

type ThermalKey = '1d' | 'annular' | 'heat_gen' | 'fin' | 'composite' | 'stress';

interface ThermalSpec {
  label: string;
  dataset: string;
  staticImg: string;
  staticCaption: string;
  range: string;
  accuracy: string;
  bcs: string;
  eq: string;
  eqNum: string;
  caption: string;
  prose: string;
}

const THERMAL_CASES: Record<ThermalKey, ThermalSpec> = {
  '1d': {
    label: '17.1 Flat Wall Conduction',
    dataset: 'thermal_1d.json',
    staticImg: './assets/images/thermal_1d/simulations/thermal_1d_temperature.png',
    staticCaption: 'Temperature drops in a perfectly straight line from 500 K on the hot side to 300 K on the cool side.',
    range: '300 K to 500 K',
    accuracy: 'Exact (0.00% error)',
    bcs: 'Hot end = 500 K, cool end = 300 K, insulated sides',
    eq: String.raw`T(x) = T_0 + (T_L - T_0)\frac{x}{L}, \qquad q_x = -k\frac{dT}{dx}`,
    eqNum: '17.1',
    caption: 'Straight-line heat flow across a uniform steel bar.',
    prose: 'Checks basic heat conduction through a flat steel slab. Temperature drops smoothly in a straight line between the hot and cold ends, matching textbook math to machine precision.',
  },
  annular: {
    label: '17.2 Curved Pipe Wall',
    dataset: 'thermal_annular.json',
    staticImg: './assets/images/thermal_annular/simulations/thermal_annular_temperature.png',
    staticCaption: 'Radial temperature contours across a curved quarter-pipe cross section.',
    range: '300 K to 500 K',
    accuracy: '< 1% difference',
    bcs: 'Inner bore = 500 K, outer surface = 300 K',
    eq: String.raw`T(r) = T_i + (T_o - T_i)\frac{\ln(r/a)}{\ln(b/a)}`,
    eqNum: '17.2',
    caption: 'Logarithmic temperature curve through a curved pipe wall.',
    prose: 'Verifies that curved building blocks compute heat flow accurately across cylindrical shapes like pipes and rocket walls.',
  },
  heat_gen: {
    label: '17.3 Internal Heating',
    dataset: 'thermal_heat_gen.json',
    staticImg: './assets/images/thermal_heat_gen/simulations/thermal_heat_gen_temperature.png',
    staticCaption: 'Temperature dome peaking in the center when heat is generated evenly throughout the block.',
    range: '0.00 to 1.638 C',
    accuracy: '< 2% difference',
    bcs: 'All 4 outer edges held at 0 C, uniform internal heat',
    eq: String.raw`-k\nabla^2 T = \dot{q}, \qquad T_{\max} = T(L/2, H/2)`,
    eqNum: '17.3',
    caption: 'Internal volumetric heating (like electrical resistance or nuclear heating) with cooled outer edges.',
    prose: 'Tests internal heat generation (like a warm battery cell or electronic chip) cooled on all four outer edges, matching the exact center peak temperature.',
  },
  fin: {
    label: '17.4 Cooling Fin',
    dataset: 'thermal_fin.json',
    staticImg: './assets/images/thermal_fin/simulations/thermal_fin_validation.png',
    staticCaption: 'Cooling fin temperature curve compared against the exact textbook formula.',
    range: '300 K to 400 K',
    accuracy: '< 3% difference',
    bcs: 'Hot base = 400 K, air cooling = 25 W/(m2 K) at 300 K',
    eq: String.raw`\frac{T(x) - T_\infty}{T_0 - T_\infty} = \frac{\cosh(m(L - x))}{\cosh(m L)}, \qquad m = \sqrt{\frac{h P}{k A_c}}`,
    eqNum: '17.4',
    caption: 'Textbook cooling-fin temperature decay curve.',
    prose: 'Models an aluminum cooling fin (like a CPU heatsink or robot motor fin) shedding heat into surrounding air, matching textbook math within 3%.',
  },
  composite: {
    label: '17.5 Two-Metal Wall',
    dataset: 'thermal_composite.json',
    staticImg: './assets/images/thermal_composite/simulations/thermal_composite_interface.png',
    staticCaption: 'Temperature bends sharply at the boundary where two metals with different heat conductivities meet.',
    range: '300 K to 500 K',
    accuracy: '< 1% interface match',
    bcs: 'Two bonded layers with different heat conductivities',
    eq: String.raw`q_x = -k_1 \left.\frac{\partial T}{\partial x}\right|_{x^-} = -k_2 \left.\frac{\partial T}{\partial x}\right|_{x^+}`,
    eqNum: '17.5',
    caption: 'Heat flow stays continuous across a two-material boundary.',
    prose: 'Verifies that when two different materials are bonded together (like copper and steel), heat flows cleanly across the seam with the expected slope change.',
  },
  stress: {
    label: '17.6 Heat-Driven Bending',
    dataset: 'thermal_stress.json',
    staticImg: './assets/images/thermal_stress/simulations/thermal_stress_deformation.png',
    staticCaption: 'A metal plate curling upward because its top surface is hotter than its bottom surface.',
    range: '300 K to 400 K',
    accuracy: 'Verified coupled load',
    bcs: 'Hot top / cool bottom + clamped left edge',
    eq: String.raw`\mathbf{f}_{\text{th}} = \int_\Omega \mathbf{B}^T \mathbf{D}\,\boldsymbol{\varepsilon}_{\text{th}}\,d\Omega, \qquad \boldsymbol{\varepsilon}_{\text{th}} = \alpha \Delta T \begin{bmatrix}1 & 1 & 0\end{bmatrix}^T`,
    eqNum: '17.6',
    caption: 'How a temperature difference creates real bending forces inside a solid.',
    prose: 'Tests our coupled heat-to-stress pipeline: heating one side of a clamped plate makes it expand and curl upward. Switch between Temperature and Stress in the viewer.',
  },
};

export const ThermalSuitePage: React.FC = () => {
  const [active, setActive] = useState<ThermalKey>('fin');
  const spec = THERMAL_CASES[active];

  return (
    <MonographChapter
      chapterLabel="Chapter 17 · Heat Flow Sanity Checks"
      title="Six Textbook Heat-Transfer Benchmarks"
      lead="Before simulating rocket chambers or satellites, we verify heat flow on six simple textbook problems: flat walls, curved pipes, internal heating, cooling fins, bonded metals, and heat-driven bending."
    >
      <EditorialTabs
        tabs={(Object.keys(THERMAL_CASES) as ThermalKey[]).map((k) => ({
          key: k,
          label: THERMAL_CASES[k].label,
        }))}
        activeKey={active}
        onChange={(k) => setActive(k as ThermalKey)}
      />

      <ReportSection number={spec.label.split(' ')[0]} title={spec.label.replace(/^\d+\.\d+\s*/, '')}>
        <p>{spec.prose}</p>
        <MathBlock tex={spec.eq} eqNumber={spec.eqNum} caption={spec.caption} />
      </ReportSection>

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <FeaViewport
            datasetFile={spec.dataset}
            figureNumber="Figure 17.1a"
            caption={`Interactive view (${spec.range}).`}
            defaultField={active === 'stress' ? 'von_mises' : 'temperature'}
            defaultColormap="coolwarm"
            temperatureUnit={active === 'heat_gen' ? 'C' : 'K'}
            heightClass="h-[380px]"
          />
          <StaticFigure
            src={spec.staticImg}
            alt={spec.staticCaption}
            figureNumber="Figure 17.1b"
            caption={spec.staticCaption}
          />
        </div>
        {active === 'stress' ? (
          <div className="pt-4">
            <StaticFigure
              src="./assets/images/thermal_stress/simulations/thermal_stress_stress_contour.png"
              alt="Thermoelastic plate Von Mises stress contour"
              figureNumber="Figure 17.2"
              caption="Internal stress created when the clamped left edge resists thermal curling."
            />
          </div>
        ) : (
          <div className="pt-4">
            <StaticFigure
              src="./assets/images/pub/thermal_suite_centerlines.png"
              alt="Analytical vs FEA centerline temperature validation across thermal suite"
              figureNumber="Figure 17.2"
              caption="CrucibleFEA predictions laid directly over exact textbook curves across the flat wall, pipe, cooling fin, and two-metal tests."
            />
          </div>
        )}
      </WideBand>

      <BooktabsTable
        tableNumber="Table 17.1"
        caption="Summary of all six heat-transfer accuracy benchmarks."
        columns={[
          { key: 'name', header: 'Test Case' },
          { key: 'bcs', header: 'Setup' },
          { key: 'range', header: 'Temperature Range', align: 'right', mono: true },
          { key: 'acc', header: 'Accuracy', align: 'right', mono: true },
        ]}
        rows={(Object.keys(THERMAL_CASES) as ThermalKey[]).map((k) => ({
          name: (
            <button
              type="button"
              onClick={() => setActive(k)}
              className={`text-left font-medium hover:underline ${
                active === k ? 'text-[var(--accent-blueprint)] font-semibold' : 'text-[var(--ink-primary)]'
              }`}
            >
              {THERMAL_CASES[k].label}
            </button>
          ),
          bcs: THERMAL_CASES[k].bcs,
          range: THERMAL_CASES[k].range,
          acc: THERMAL_CASES[k].accuracy,
        }))}
      />
    </MonographChapter>
  );
};
