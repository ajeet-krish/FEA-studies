import React, { useEffect, useState } from 'react';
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
import { Eye, X } from 'lucide-react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import { KpiGrid, SectionCard, SpecTable, StatusBadge } from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

interface MatrixItem {
  id: string;
  name: string;
  category: string;
  element: string;
  metric: string;
  dataset: string;
}

const ALL_BENCHMARKS: MatrixItem[] = [
  { id: 'patch', name: 'Patch Test (Constant Stress)', category: '2D Structural', element: 'Q4', metric: 'Exact 200 MPa (0% err)', dataset: 'patch.json' },
  { id: 'michell', name: '3-Bar Michell Truss', category: '2D Truss', element: 'Bar2', metric: 'Exact analytical nodal disp', dataset: 'michell.json' },
  { id: 'cantilever', name: 'Cantilever Beam (32x8)', category: '2D Structural', element: 'Q8', metric: '0.139 mm (< 1% vs E-B)', dataset: 'cantilever_32.json' },
  { id: 'cook', name: "Cook's Skewed Membrane", category: '2D Structural', element: 'Q8', metric: '13.68 mm reference match', dataset: 'cook_32.json' },
  { id: 'plate_hole', name: 'Plate with Circular Hole', category: '2D Structural', element: 'Q8 / ZZ', metric: 'Kirsch SCF Kt = 3.00', dataset: 'plate_hole.json' },
  { id: 'lbracket', name: 'L-Bracket Re-entrant Corner', category: '2D Structural', element: 'Q4', metric: 'Corner singularity captured', dataset: 'lbracket.json' },
  { id: 'thermal_cyl', name: '2D Thick Cylinder (Lame)', category: 'Thermoelastic', element: 'Q4', metric: 'Hoop + thermal validated', dataset: 'thermal_cylinder.json' },
  { id: 'cantilever_3d', name: '3D Cantilever Beam', category: '3D Hex', element: 'H8', metric: '0.174 mm (< 2% vs E-B)', dataset: 'cantilever_3d.json' },
  { id: 'plate_hole_3d', name: '3D Plate with Hole', category: '3D Hex', element: 'H8', metric: '3D SCF captured', dataset: 'plate_hole_3d.json' },
  { id: 'lame_3d', name: '3D Lame Thick Cylinder', category: '3D Hex', element: 'H8', metric: '< 3% vs Lame exact', dataset: 'lame_3d.json' },
  { id: 'lug_bracket', name: '3D Aerospace Lug Bracket', category: 'Flagship 3D', element: 'T10', metric: 'FoS 5.87 · Ktn 2.38', dataset: 'lug_bracket.json' },
  { id: 'nozzle', name: '3D Rocket Chamber', category: 'Flagship 3D', element: 'T10', metric: '0.037% T · 0.58% Hoop L2', dataset: 'nozzle_thermoelastic.json' },
  { id: 'modal', name: 'Cantilever Modal Modes 1 to 3', category: 'Dynamics', element: 'Q4', metric: '0.28% to 1.24% vs E-B', dataset: 'modal.json' },
  { id: 'nonlinear', name: 'Total Lagrangian Cantilever', category: 'Nonlinear', element: 'Q4', metric: '-27.0 mm foreshortening', dataset: 'nonlinear.json' },
  { id: 'contact', name: 'Frictionless Crowned Contact', category: 'Contact', element: 'Q4', metric: '1.5e-12% equilibrium err', dataset: 'contact.json' },
  { id: 't_1d', name: '1D Steady Heat Conduction', category: 'Thermal 2D', element: 'Q4', metric: 'Exact linear T(x)', dataset: 'thermal_1d.json' },
  { id: 't_annular', name: 'Annular Cylinder Conduction', category: 'Thermal 2D', element: 'Q4', metric: '< 1% vs log T(r)', dataset: 'thermal_annular.json' },
  { id: 't_heatgen', name: 'Volumetric Heat Generation', category: 'Thermal 2D', element: 'Q4', metric: '< 2% vs Fourier series', dataset: 'thermal_heat_gen.json' },
  { id: 't_fin', name: 'Convective Cooling Fin', category: 'Thermal 2D', element: 'Q4', metric: '< 3% vs cosh profile', dataset: 'thermal_fin.json' },
  { id: 't_comp', name: 'Multi-Material Composite & Stress', category: 'Thermal 2D', element: 'Q4', metric: '< 1% interface continuity', dataset: 'thermal_stress.json' },
];

export const VerificationScalingPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const [inspectItem, setInspectItem] = useState<MatrixItem | null>(null);
  const scalingCases = benchmarks?.scaling?.cases ?? [];

  useEffect(() => {
    if (!inspectItem) return;
    const onKey = (e: KeyboardEvent) => {
      if (e.key === 'Escape') setInspectItem(null);
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, [inspectItem]);

  return (
    <div className="space-y-8">
      <header className="space-y-2 border-b border-[var(--border-hairline)] pb-5">
        <div className="flex items-center gap-2">
          <span className="font-mono text-[11px] font-medium uppercase tracking-wider text-[var(--accent-primary)]">
            Verification, Scaling &amp; Theory
          </span>
          <StatusBadge label="20 / 20 VERIFIED · 74 GTESTS" tone="pass" />
        </div>
        <h1 className="text-2xl font-semibold tracking-tight text-[var(--text-primary)] sm:text-3xl">
          V&amp;V Matrix, Solver Scaling &amp; Formulations
        </h1>
        <p className="max-w-3xl text-sm leading-relaxed text-[var(--text-secondary)]">
          Complete verification scorecard across all 20 solver benchmarks (click Inspect on any row to open its live
          Three.js 2D/3D viewport), Eigen SimplicialLDLT vs OpenMP CG scaling benchmarks, and core FEA equations.
        </p>
      </header>

      <KpiGrid
        cols={4}
        items={[
          { label: 'Google Test Suite', value: '74 / 74', detail: 'Zero failures on macOS & CI', accent: 'emerald' },
          { label: 'Peak Scaling Mesh', value: '12,177 DOF', detail: '3D H8 block benchmark', accent: 'primary' },
          { label: 'Eigen LDLT (12k DOF)', value: '1,302 ms', detail: 'Direct sparse Cholesky', accent: 'amber' },
          { label: 'OpenMP PCG (12k DOF)', value: '270 ms', detail: '4.8x faster than direct LDLT', accent: 'emerald' },
        ]}
      />

      {/* Scaling Chart */}
      {scalingCases.length > 0 && (
        <SectionCard
          title="3D Solver Scaling: Eigen SimplicialLDLT vs OpenMP Jacobi-PCG"
          subtitle="Measured solve times (ms) on 3D H8 meshes from 243 DOFs up to 12,177 DOFs."
        >
          <div className="h-64 w-full">
            <ResponsiveContainer width="100%" height="100%">
              <LineChart data={scalingCases} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                <CartesianGrid strokeDasharray="3 3" stroke="var(--border-hairline)" />
                <XAxis dataKey="dofs" tick={{ fontSize: 11 }} stroke="var(--text-muted)" />
                <YAxis tick={{ fontSize: 11 }} stroke="var(--text-muted)" unit=" ms" />
                <Tooltip contentStyle={{ backgroundColor: 'var(--bg-surface)', borderColor: 'var(--border-hairline)', fontSize: 11 }} />
                <Legend wrapperStyle={{ fontSize: 11 }} />
                <Line type="monotone" dataKey="ldlt_solve_ms" name="Eigen SimplicialLDLT (ms)" stroke="#D97706" strokeWidth={2} />
                <Line type="monotone" dataKey="cg_solve_ms" name="OpenMP Jacobi-PCG (ms)" stroke="#1D4ED8" strokeWidth={2} />
              </LineChart>
            </ResponsiveContainer>
          </div>
        </SectionCard>
      )}

      {/* Full 20-Case V&V Matrix */}
      <SpecTable
        caption="Complete 20-Benchmark Verification Matrix (Click Inspect for Live WebGL)"
        columns={[
          { key: 'name', header: 'Benchmark Case' },
          { key: 'category', header: 'Domain' },
          { key: 'element', header: 'Element', mono: true },
          { key: 'metric', header: 'Verified Result', mono: true },
          { key: 'status', header: 'Status', align: 'right' },
          { key: 'action', header: 'Viewport', align: 'right' },
        ]}
        rows={ALL_BENCHMARKS.map((item) => ({
          name: <span className="font-medium text-[var(--text-primary)]">{item.name}</span>,
          category: item.category,
          element: item.element,
          metric: item.metric,
          status: <StatusBadge label="PASS" tone="pass" />,
          action: (
            <button
              type="button"
              onClick={() => setInspectItem(item)}
              className="inline-flex items-center gap-1 rounded-md border border-[var(--border-hairline)] bg-[var(--bg-subtle)]/60 px-2 py-1 font-mono text-[11px] font-medium text-[var(--accent-primary)] transition hover:bg-[var(--accent-primary)] hover:text-white active:scale-[0.98]"
            >
              <Eye className="h-3 w-3" />
              <span>Inspect</span>
            </button>
          ),
        }))}
      />

      {/* Core Finite Element Formulations */}
      <div className="grid grid-cols-1 gap-4 lg:grid-cols-2">
        <SectionCard
          title="Isoparametric Stiffness & Gauss Quadrature"
          subtitle="Unified 2D (Q4/Q8) and 3D (H8/T4/T10) weak-form assembly into CSR sparse storage."
        >
          <MathBlock
            tex={String.raw`\mathbf{K}^e = \int_{\Omega_e} \mathbf{B}^T \mathbf{D}\,\mathbf{B}\,d\Omega \approx \sum_{q=1}^{n_q} w_q\,\mathbf{B}(\boldsymbol{\xi}_q)^T \mathbf{D}\,\mathbf{B}(\boldsymbol{\xi}_q)\,|\det \mathbf{J}(\boldsymbol{\xi}_q)|`}
          />
        </SectionCard>

        <SectionCard
          title="Symmetric Dirichlet Elimination & Stress Recovery"
          subtitle="Preserves SPD matrix structure for Cholesky LDLT and Preconditioned Conjugate Gradient."
        >
          <MathBlock
            tex={String.raw`\mathbf{K}_{ff}\,\mathbf{u}_f = \mathbf{f}_f - \mathbf{K}_{fc}\,\bar{\mathbf{u}}_c, \qquad \sigma_{\text{vM}} = \sqrt{\frac{1}{2}\left[(\sigma_1-\sigma_2)^2 + (\sigma_2-\sigma_3)^2 + (\sigma_3-\sigma_1)^2\right]}`}
          />
        </SectionCard>
      </div>

      {/* Live Inspection Modal Drawer */}
      {inspectItem && (
        <div
          className="fixed inset-0 z-50 flex items-center justify-center bg-black/55 p-4 backdrop-blur-xs"
          onClick={() => setInspectItem(null)}
        >
          <div
            className="w-full max-w-4xl rounded-xl border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-4 shadow-2xl"
            onClick={(e) => e.stopPropagation()}
          >
            <div className="mb-3 flex items-center justify-between border-b border-[var(--border-hairline)] pb-3">
              <div>
                <div className="font-mono text-[11px] uppercase text-[var(--accent-primary)]">
                  {inspectItem.category} · {inspectItem.element}
                </div>
                <h3 className="text-base font-semibold text-[var(--text-primary)]">{inspectItem.name}</h3>
              </div>
              <button
                type="button"
                onClick={() => setInspectItem(null)}
                className="rounded-lg border border-[var(--border-hairline)] p-1.5 text-[var(--text-secondary)] hover:text-[var(--text-primary)]"
              >
                <X className="h-4 w-4" />
              </button>
            </div>
            <FeaViewport
              datasetFile={inspectItem.dataset}
              title={`${inspectItem.name} · ${inspectItem.metric}`}
              heightClass="h-[460px]"
            />
          </div>
        </div>
      )}
    </div>
  );
};
