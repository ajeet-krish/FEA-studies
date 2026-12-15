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
    label: '7.1 1D Conduction',
    dataset: 'thermal_1d.json',
    staticImg: './assets/images/thermal_1d/simulations/thermal_1d_temperature.png',
    staticCaption: 'Static Matplotlib temperature contour verifying exact linear variation between 500 K and 300 K.',
    range: '300 K to 500 K',
    accuracy: 'Machine precision',
    bcs: 'T(0) = 500 K, T(L) = 300 K, insulated top/bottom',
    eq: String.raw`T(x) = T_0 + (T_L - T_0)\frac{x}{L}, \qquad q_x = -k\frac{dT}{dx}`,
    eqNum: '7.1',
    caption: 'Linear steady-state conduction reproduced exactly by Q4 bilinear elements.',
    prose: 'Validates Fourier conductivity matrix assembly and essential temperature boundary conditions along a uniform steel slab (k = 45 W/(m K)).',
  },
  annular: {
    label: '7.2 Annular Cylinder',
    dataset: 'thermal_annular.json',
    staticImg: './assets/images/thermal_annular/simulations/thermal_annular_temperature.png',
    staticCaption: 'Static Matplotlib radial conduction contour across the quarter-annulus mesh.',
    range: '300 K to 500 K',
    accuracy: '< 1% L2 error',
    bcs: 'Ti(r=a) = 500 K, To(r=b) = 300 K',
    eq: String.raw`T(r) = T_i + (T_o - T_i)\frac{\ln(r/a)}{\ln(b/a)}`,
    eqNum: '7.2',
    caption: 'Axisymmetric logarithmic temperature profile solved on a curved 2D mesh.',
    prose: 'Confirms accurate isoparametric Jacobian mapping and radial heat flux continuity on curved annular geometries (1,930 nodes).',
  },
  heat_gen: {
    label: '7.3 Heat Generation',
    dataset: 'thermal_heat_gen.json',
    staticImg: './assets/images/thermal_heat_gen/simulations/thermal_heat_gen_temperature.png',
    staticCaption: 'Static Matplotlib temperature distribution under uniform internal volumetric heat generation.',
    range: '0.00 to 1.638 C',
    accuracy: '< 2% vs Fourier series',
    bcs: 'T = 0 on all 4 walls, uniform q_dot > 0',
    eq: String.raw`-k\nabla^2 T = \dot{q}, \qquad T_{\max} = T(L/2, H/2)`,
    eqNum: '7.3',
    caption: 'Steady Poisson diffusion with consistent 2x2 Gauss-integrated nodal source vector.',
    prose: 'Verifies volumetric heat source integration against the analytical 2D Fourier series peak temperature at the domain center.',
  },
  fin: {
    label: '7.4 Convective Fin',
    dataset: 'thermal_fin.json',
    staticImg: './assets/images/thermal_fin/simulations/thermal_fin_validation.png',
    staticCaption: 'Static Matplotlib validation comparing Q4 convective fin temperature against analytical cosh(m(L-x)) decay.',
    range: '300 K to 400 K',
    accuracy: '< 3% vs cosh profile',
    bcs: 'Base T0 = 400 K, h = 25 W/(m2 K), T_inf = 300 K',
    eq: String.raw`\frac{T(x) - T_\infty}{T_0 - T_\infty} = \frac{\cosh(m(L - x))}{\cosh(m L)}, \qquad m = \sqrt{\frac{h P}{k A_c}}`,
    eqNum: '7.4',
    caption: 'Robin convective stiffness matrix and ambient load vector along cooling surfaces.',
    prose: 'Demonstrates surface convection (Robin) boundary enforcement on an aluminum fin (k = 237 W/(m K)).',
  },
  composite: {
    label: '7.5 Composite Wall',
    dataset: 'thermal_composite.json',
    staticImg: './assets/images/thermal_composite/simulations/thermal_composite_interface.png',
    staticCaption: 'Static Matplotlib profile highlighting the piecewise-linear temperature slope discontinuity at the k1/k2 interface.',
    range: '300 K to 500 K',
    accuracy: '< 1% interface T',
    bcs: 'Two-layer conductivity jump across mid-plane',
    eq: String.raw`q_x = -k_1 \left.\frac{\partial T}{\partial x}\right|_{x^-} = -k_2 \left.\frac{\partial T}{\partial x}\right|_{x^+}`,
    eqNum: '7.5',
    caption: 'Natural heat flux continuity across dissimilar thermal conductivity layers.',
    prose: 'Validates per-element material property lookup and continuous temperature with discontinuous gradient at material interfaces.',
  },
  stress: {
    label: '7.6 Thermoelastic Bending',
    dataset: 'thermal_stress.json',
    staticImg: './assets/images/thermal_stress/simulations/thermal_stress_deformation.png',
    staticCaption: 'Static Matplotlib thermoelastic bending deformation induced by a through-thickness thermal gradient.',
    range: '300 K to 400 K',
    accuracy: 'Verified coupled load',
    bcs: 'Through-thickness gradient + clamped left edge',
    eq: String.raw`\mathbf{f}_{\text{th}} = \int_\Omega \mathbf{B}^T \mathbf{D}\,\boldsymbol{\varepsilon}_{\text{th}}\,d\Omega, \qquad \boldsymbol{\varepsilon}_{\text{th}} = \alpha \Delta T \begin{bmatrix}1 & 1 & 0\end{bmatrix}^T`,
    eqNum: '7.6',
    caption: 'Consistent nodal thermal force vector driving elastic plate bending.',
    prose: 'Demonstrates the weakly coupled 2D thermal-to-structural pipeline. Switch between Temperature and Von Mises Stress in the interactive viewport.',
  },
};

export const ThermalSuitePage: React.FC = () => {
  const [active, setActive] = useState<ThermalKey>('fin');
  const spec = THERMAL_CASES[active];

  return (
    <MonographChapter
      chapterLabel="Chapter 07 · Thermal & Thermoelastic Verification"
      title="Steady-State Heat Conduction & Thermal Stress Suite"
      lead="Six analytical thermal benchmarks verifying Fourier conduction, curved isoparametric mapping, volumetric heat generation, Robin convection boundaries, multi-material interfaces, and thermoelastic coupling."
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
            figureNumber="Figure 7.1a"
            caption={`Interactive thermal/structural field (${spec.range}).`}
            defaultField={active === 'stress' ? 'von_mises' : 'temperature'}
            defaultColormap="coolwarm"
            temperatureUnit={active === 'heat_gen' ? 'C' : 'K'}
            heightClass="h-[380px]"
          />
          <StaticFigure
            src={spec.staticImg}
            alt={spec.staticCaption}
            figureNumber="Figure 7.1b"
            caption={spec.staticCaption}
          />
        </div>
        {active === 'stress' ? (
          <div className="pt-4">
            <StaticFigure
              src="./assets/images/thermal_stress/simulations/thermal_stress_stress_contour.png"
              alt="Thermoelastic plate Von Mises stress contour"
              figureNumber="Figure 7.2"
              caption="Coupled thermoelastic Von Mises stress distribution induced by constrained thermal bending."
            />
          </div>
        ) : (
          <div className="pt-4">
            <StaticFigure
              src="./assets/images/pub/thermal_suite_centerlines.png"
              alt="Analytical vs FEA centerline temperature validation across thermal suite"
              figureNumber="Figure 7.2"
              caption="Analytical versus CrucibleFEA Q4 centerline temperature profiles across the 1D, annular, convective fin, and composite benchmarks."
            />
          </div>
        )}
      </WideBand>

      <BooktabsTable
        tableNumber="Table 7.1"
        caption="Summary of all six steady-state thermal and thermoelastic verification benchmarks."
        columns={[
          { key: 'name', header: 'Benchmark' },
          { key: 'bcs', header: 'Boundary Conditions' },
          { key: 'range', header: 'T Range', align: 'right', mono: true },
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
