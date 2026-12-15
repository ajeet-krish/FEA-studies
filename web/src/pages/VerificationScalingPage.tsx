import React, { useEffect, useState } from 'react';
import { Eye, X } from 'lucide-react';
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
  { id: 'michell', name: '3-Bar Michell Truss', category: '2D Truss', element: 'Bar2', metric: 'Exact nodal displacement', dataset: 'michell.json' },
  { id: 'cantilever', name: 'Cantilever Beam (32x8)', category: '2D Structural', element: 'Q8', metric: '0.139 mm (< 1% vs E-B)', dataset: 'cantilever_32.json' },
  { id: 'cook', name: "Cook's Skewed Membrane", category: '2D Structural', element: 'Q8', metric: '13.68 mm reference match', dataset: 'cook_32.json' },
  { id: 'plate_hole', name: 'Plate with Circular Hole', category: '2D Structural', element: 'Q8 / ZZ', metric: 'Kirsch SCF Kt = 3.00', dataset: 'plate_hole.json' },
  { id: 'lbracket', name: 'L-Bracket Re-entrant Corner', category: '2D Structural', element: 'Q4', metric: 'Corner singularity captured', dataset: 'lbracket.json' },
  { id: 'thermal_cyl', name: '2D Thick Cylinder (Lame)', category: 'Thermoelastic', element: 'Q4', metric: 'Hoop + thermal validated', dataset: 'thermal_cylinder.json' },
  { id: 'cantilever_3d', name: '3D Cantilever Beam', category: '3D Hex', element: 'H8', metric: '0.174 mm (< 2% vs E-B)', dataset: 'cantilever_3d.json' },
  { id: 'plate_hole_3d', name: '3D Plate with Hole', category: '3D Hex', element: 'H8', metric: '3D SCF captured', dataset: 'plate_hole_3d.json' },
  { id: 'lame_3d', name: '3D Lame Thick Cylinder', category: '3D Hex', element: 'H8', metric: '< 3% vs Lame exact', dataset: 'lame_3d.json' },
  { id: 'lug_bracket', name: '3D Aerospace Lug Bracket', category: 'Flagship 3D', element: 'T10', metric: 'FoS 5.87 / Ktn 2.38', dataset: 'lug_bracket.json' },
  { id: 'nozzle', name: '3D Rocket Chamber', category: 'Flagship 3D', element: 'T10', metric: '0.037% T / 0.58% Hoop L2', dataset: 'nozzle_thermoelastic.json' },
  { id: 'modal', name: 'Cantilever Modal Modes 1 to 3', category: 'Dynamics', element: 'Q4', metric: '0.28% to 1.24% vs E-B', dataset: 'modal.json' },
  { id: 'nonlinear', name: 'Total Lagrangian Cantilever', category: 'Nonlinear', element: 'Q4', metric: '-27.0 mm foreshortening', dataset: 'nonlinear.json' },
  { id: 'contact', name: 'Frictionless Crowned Contact', category: 'Contact', element: 'Q4', metric: '1.5e-12% equilibrium err', dataset: 'contact.json' },
  { id: 't_1d', name: '1D Steady Heat Conduction', category: 'Thermal 2D', element: 'Q4', metric: 'Exact linear T(x)', dataset: 'thermal_1d.json' },
  { id: 't_annular', name: 'Annular Cylinder Conduction', category: 'Thermal 2D', element: 'Q4', metric: '< 1% vs log T(r)', dataset: 'thermal_annular.json' },
  { id: 't_heatgen', name: 'Volumetric Heat Generation', category: 'Thermal 2D', element: 'Q4', metric: '< 2% vs Fourier series', dataset: 'thermal_heat_gen.json' },
  { id: 't_fin', name: 'Convective Cooling Fin', category: 'Thermal 2D', element: 'Q4', metric: '< 3% vs cosh profile', dataset: 'thermal_fin.json' },
  { id: 't_comp', name: 'Multi-Material & Thermal Stress', category: 'Thermal 2D', element: 'Q4', metric: '< 1% interface continuity', dataset: 'thermal_stress.json' },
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
    <MonographChapter
      chapterLabel="Chapter 08 · Verification, Scaling & Theory"
      title="V&V Matrix, Solver Scaling & Formulations"
      lead="Consolidated verification matrix covering all 20 solver benchmarks, measured 3D solver scaling between Eigen SimplicialLDLT and OpenMP Jacobi-PCG, and core finite element equations."
    >
      <ReportSection number="8.1" title="3D Solver Scaling: Direct LDLT vs OpenMP PCG">
        <p>
          As 3D meshes grow past several thousand degrees of freedom, direct sparse Cholesky fill-in scales
          superlinearly in both memory and factorization time. Benchmarking 3D H8 hexahedral blocks from 243 DOFs up
          to 12,177 DOFs shows that OpenMP-parallelized Jacobi-preconditioned Conjugate Gradient overtakes direct
          LDLT cleanly on larger 3D systems, solving 12,177 DOFs in 270 ms compared to 1,302 ms for direct LDLT
          (a 4.8x speedup).
        </p>
      </ReportSection>

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/scaling_loglog_speedup.png"
            alt="Log-log solver complexity scaling and OpenMP PCG speedup"
            figureNumber="Figure 12.1a"
            caption="(a) Log-log solve time scaling with empirical complexity exponents and (b) OpenMP PCG speedup ratio over direct LDLT."
          />
          <StaticFigure
            src="./assets/images/pub/vv_master_scorecard.png"
            alt="CrucibleFEA master verification accuracy scorecard"
            figureNumber="Figure 12.1b"
            caption="Master verification error summary (log scale) across analytical, conservation, and modal benchmarks against 5% engineering tolerance."
          />
        </div>
      </WideBand>

      {scalingCases.length > 0 && (
        <BooktabsTable
          wide
          tableNumber="Table 8.1"
          caption="Measured 3D H8 solver timings for Eigen SimplicialLDLT and OpenMP Jacobi-PCG."
          columns={[
            { key: 'mesh', header: 'Mesh', mono: true },
            { key: 'dofs', header: 'DOFs', align: 'right', mono: true },
            { key: 'ldlt', header: 'LDLT Solve (ms)', align: 'right', mono: true },
            { key: 'cg', header: 'OpenMP PCG (ms)', align: 'right', mono: true },
            { key: 'iters', header: 'CG Iters', align: 'right', mono: true },
          ]}
          rows={scalingCases.map((c) => ({
            mesh: `${c.nx}x${c.ny}x${c.nz}`,
            dofs: c.dofs.toLocaleString(),
            ldlt: c.ldlt_solve_ms.toFixed(1),
            cg: c.cg_solve_ms.toFixed(1),
            iters: String(c.cg_iters),
          }))}
        />
      )}

      <ReportSection number="8.2" title="Complete 20-Benchmark Verification Matrix">
        <p>
          Table 8.2 lists all 20 verification cases across 2D, 3D, thermal, modal, nonlinear, and contact physics,
          backed by 74 passing Google Test unit and integration checks. Selecting Inspect on any row opens the live
          Drafting-Frame WebGL viewer for that dataset.
        </p>
      </ReportSection>

      <BooktabsTable
        wide
        tableNumber="Table 8.2"
        caption="Master verification matrix across all 20 CrucibleFEA benchmarks."
        columns={[
          { key: 'name', header: 'Benchmark Case' },
          { key: 'category', header: 'Domain' },
          { key: 'element', header: 'Element', mono: true },
          { key: 'metric', header: 'Verified Result', mono: true },
          { key: 'action', header: 'Viewport', align: 'right' },
        ]}
        rows={ALL_BENCHMARKS.map((item) => ({
          name: <span className="font-medium text-[var(--ink-primary)]">{item.name}</span>,
          category: item.category,
          element: item.element,
          metric: item.metric,
          action: (
            <button
              type="button"
              onClick={() => setInspectItem(item)}
              className="inline-flex items-center gap-1 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-2 py-1 font-mono text-[11px] font-medium text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
            >
              <Eye className="h-3 w-3" />
              <span>Inspect</span>
            </button>
          ),
        }))}
      />

      <ReportSection number="8.3" title="Core Finite Element Formulations">
        <p>
          Element stiffness matrices are evaluated via Gauss quadrature in natural coordinates and transformed via
          isoparametric Jacobians before CSR assembly and symmetric Dirichlet elimination:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{K}^e = \int_{\Omega_e} \mathbf{B}^T \mathbf{D}\,\mathbf{B}\,d\Omega \approx \sum_{q=1}^{n_q} w_q\,\mathbf{B}(\boldsymbol{\xi}_q)^T \mathbf{D}\,\mathbf{B}(\boldsymbol{\xi}_q)\,|\det \mathbf{J}(\boldsymbol{\xi}_q)|`}
          eqNumber="8.1"
          caption="Isoparametric element stiffness integration across 2D (Q4/Q8) and 3D (H8/T4/T10) elements."
        />
        <MathBlock
          tex={String.raw`\mathbf{K}_{ff}\,\mathbf{u}_f = \mathbf{f}_f - \mathbf{K}_{fc}\,\bar{\mathbf{u}}_c, \qquad \sigma_{\text{vM}} = \sqrt{\frac{1}{2}\left[(\sigma_1-\sigma_2)^2 + (\sigma_2-\sigma_3)^2 + (\sigma_3-\sigma_1)^2\right]}`}
          eqNumber="8.2"
          caption="Symmetric Dirichlet elimination preserving positive definiteness and 3D Von Mises yield invariant."
        />
      </ReportSection>

      {inspectItem && (
        <div
          className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 p-4"
          onClick={() => setInspectItem(null)}
        >
          <div
            className="w-full max-w-4xl border border-[var(--rule-strong)] bg-[var(--bg-canvas)] p-4 shadow-2xl"
            onClick={(e) => e.stopPropagation()}
          >
            <div className="mb-3 flex items-center justify-between border-b border-[var(--rule-hairline)] pb-2.5">
              <div>
                <div className="font-mono text-[11px] uppercase text-[var(--accent-blueprint)]">
                  {inspectItem.category} · {inspectItem.element}
                </div>
                <h3 className="font-serif-body text-lg font-semibold text-[var(--ink-primary)]">
                  {inspectItem.name}
                </h3>
              </div>
              <button
                type="button"
                onClick={() => setInspectItem(null)}
                aria-label="Close inspection modal"
                className="rounded-[2px] border border-[var(--rule-hairline)] p-1.5 text-[var(--ink-secondary)] hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)]"
              >
                <X className="h-4 w-4" />
              </button>
            </div>
            <FeaViewport
              datasetFile={inspectItem.dataset}
              figureNumber={inspectItem.name}
              caption={inspectItem.metric}
              heightClass="h-[460px]"
            />
          </div>
        </div>
      )}
    </MonographChapter>
  );
};
