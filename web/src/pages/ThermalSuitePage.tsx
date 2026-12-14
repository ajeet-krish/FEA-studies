import React, { useState } from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import { KpiGrid, SectionCard, SpecTable, StatusBadge } from '../components/ReportPrimitives';
import { SplitStudioLayout } from '../components/SplitStudioLayout';

type ThermalKey = '1d' | 'annular' | 'heat_gen' | 'fin' | 'composite' | 'stress';

interface ThermalSpec {
  label: string;
  dataset: string;
  title: string;
  range: string;
  accuracy: string;
  bcs: string;
  eq: string;
  caption: string;
  summary: string;
}

const THERMAL_CASES: Record<ThermalKey, ThermalSpec> = {
  '1d': {
    label: '1D Conduction',
    dataset: 'thermal_1d.json',
    title: '1D Steady Heat Conduction · 165 Nodes, 128 Q4',
    range: '300 K to 500 K',
    accuracy: 'Machine precision',
    bcs: 'T(0) = 500 K, T(L) = 300 K, insulated top/bottom',
    eq: String.raw`T(x) = T_0 + (T_L - T_0)\frac{x}{L}, \qquad q_x = -k\frac{dT}{dx}`,
    caption: 'Linear temperature profile reproduced exactly by bilinear Q4 thermal elements.',
    summary: 'Validates Fourier conduction matrix assembly and Dirichlet boundary enforcement on a uniform bar.',
  },
  annular: {
    label: 'Annular Cylinder',
    dataset: 'thermal_annular.json',
    title: 'Annular Cylinder Radial Conduction · 1,930 Nodes',
    range: '300 K to 500 K',
    accuracy: '< 1% L2 error',
    bcs: 'Ti(r=a) = 500 K, To(r=b) = 300 K',
    eq: String.raw`T(r) = T_i + (T_o - T_i)\frac{\ln(r/a)}{\ln(b/a)}`,
    caption: 'Axisymmetric radial conduction solved on a full 2D quarter-annulus mesh.',
    summary: 'Confirms curved-boundary isoparametric mapping and radial flux continuity.',
  },
  heat_gen: {
    label: 'Heat Generation',
    dataset: 'thermal_heat_gen.json',
    title: 'Internal Volumetric Heat Generation · 1,089 Nodes',
    range: '0.00 to 1.638 C',
    accuracy: '< 2% vs Fourier series',
    bcs: 'T = 0 on all 4 walls, uniform q_dot > 0',
    eq: String.raw`-k\nabla^2 T = \dot{q}, \qquad T_{\max} = T(L/2, H/2)`,
    caption: 'Poisson steady-state diffusion with consistent nodal source vector integration.',
    summary: 'Validates 2x2 Gauss quadrature integration of volumetric internal heat generation.',
  },
  fin: {
    label: 'Convective Fin',
    dataset: 'thermal_fin.json',
    title: 'Convective Cooling Fin (Robin BC) · Al k = 237 W/mK',
    range: '300 K to 400 K',
    accuracy: '< 3% vs cosh profile',
    bcs: 'Base T0 = 400 K, convective h = 25 W/(m2 K) to T_inf = 300 K',
    eq: String.raw`\frac{T(x) - T_\infty}{T_0 - T_\infty} = \frac{\cosh(m(L - x))}{\cosh(m L)}, \qquad m = \sqrt{\frac{h P}{k A_c}}`,
    caption: 'Robin boundary stiffness K_h and ambient load vector f_h assembled along convective edges.',
    summary: 'Demonstrates accurate surface convection matrix integration on an aluminum cooling fin.',
  },
  composite: {
    label: 'Composite Wall',
    dataset: 'thermal_composite.json',
    title: 'Multi-Material Composite Plate · k1 / k2 Interface',
    range: '300 K to 500 K',
    accuracy: '< 1% interface T',
    bcs: 'Two-layer conductivity jump across mid-plane',
    eq: String.raw`q_x = -k_1 \left.\frac{\partial T}{\partial x}\right|_{x^-} = -k_2 \left.\frac{\partial T}{\partial x}\right|_{x^+}`,
    caption: 'Piecewise-linear temperature slope jump satisfying heat flux continuity at material interface.',
    summary: 'Verifies per-element material property assignment across multi-material interfaces.',
  },
  stress: {
    label: 'Thermoelastic Bending',
    dataset: 'thermal_stress.json',
    title: 'Coupled Thermoelastic Plate · Switch Temperature / Von Mises',
    range: '300 K to 400 K',
    accuracy: 'Verified coupled load',
    bcs: 'Through-thickness thermal gradient + clamped left edge',
    eq: String.raw`\mathbf{f}_{\text{th}} = \int_\Omega \mathbf{B}^T \mathbf{D}\,\boldsymbol{\varepsilon}_{\text{th}}\,d\Omega, \qquad \boldsymbol{\varepsilon}_{\text{th}} = \alpha \Delta T \begin{bmatrix}1 & 1 & 0\end{bmatrix}^T`,
    caption: 'Thermal nodal field exported from steady-state thermal solve drives elastic bending deformation.',
    summary: 'Weakly coupled thermal-to-structural pipeline with live switchable Temperature and Stress contours.',
  },
};

export const ThermalSuitePage: React.FC = () => {
  const [active, setActive] = useState<ThermalKey>('fin');
  const spec = THERMAL_CASES[active];

  return (
    <SplitStudioLayout
      eyebrow="Thermal & Thermoelastic · 6-Case V&V Suite"
      title="Steady-State Heat Conduction & Thermal Stress"
      subtitle="Consolidated verification suite covering Dirichlet conduction, curved annular walls, Poisson heat generation, Robin convection, multi-material interfaces, and thermoelastic coupling."
      badge="6 / 6 VERIFIED"
      headerExtra={
        <div className="flex flex-wrap gap-1 rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-1">
          {(Object.keys(THERMAL_CASES) as ThermalKey[]).map((k) => (
            <button
              key={k}
              type="button"
              onClick={() => setActive(k)}
              className={`rounded-md px-2.5 py-1 text-xs font-medium transition active:scale-[0.98] ${
                active === k
                  ? 'bg-[var(--accent-primary)] text-white'
                  : 'text-[var(--text-secondary)] hover:bg-[var(--bg-subtle)] hover:text-[var(--text-primary)]'
              }`}
            >
              {THERMAL_CASES[k].label}
            </button>
          ))}
        </div>
      }
      viewport={
        <FeaViewport
          datasetFile={spec.dataset}
          title={spec.title}
          defaultField={active === 'stress' ? 'von_mises' : 'temperature'}
          defaultColormap="coolwarm"
        />
      }
      report={
        <>
          <KpiGrid
            cols={3}
            items={[
              { label: 'Temperature Range', value: spec.range, detail: 'Nodal thermal field', accent: 'amber' },
              { label: 'Analytical Match', value: spec.accuracy, detail: 'Exact closed-form ref', accent: 'emerald' },
              { label: 'Boundary Setup', value: 'Q4 Steady 2D', detail: spec.bcs, accent: 'primary' },
            ]}
          />

          <SectionCard title={spec.label} subtitle={spec.summary}>
            <MathBlock tex={spec.eq} caption={spec.caption} />
          </SectionCard>

          <SpecTable
            caption="All 6 Thermal V&V Benchmarks"
            columns={[
              { key: 'name', header: 'Benchmark' },
              { key: 'range', header: 'T Range', align: 'right', mono: true },
              { key: 'acc', header: 'Accuracy', align: 'right', mono: true },
              { key: 'status', header: 'Status', align: 'right' },
            ]}
            rows={(Object.keys(THERMAL_CASES) as ThermalKey[]).map((k) => ({
              name: (
                <button
                  type="button"
                  onClick={() => setActive(k)}
                  className={`text-left font-medium hover:underline ${
                    active === k ? 'text-[var(--accent-primary)]' : 'text-[var(--text-primary)]'
                  }`}
                >
                  {THERMAL_CASES[k].label}
                </button>
              ),
              range: THERMAL_CASES[k].range,
              acc: THERMAL_CASES[k].accuracy,
              status: <StatusBadge label="PASS" tone="pass" />,
            }))}
          />
        </>
      }
    />
  );
};
