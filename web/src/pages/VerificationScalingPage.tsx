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
  { id: 'patch', name: 'Uniform Stretch Check (Patch Test)', category: '2D Structural', element: 'Q4', metric: 'Exact 200 MPa (0% err)', dataset: 'patch.json' },
  { id: 'michell', name: '3-Bar Truss', category: '2D Truss', element: 'Bar2', metric: 'Exact nodal deflection', dataset: 'michell.json' },
  { id: 'cantilever', name: 'Bending Beam (32x8)', category: '2D Structural', element: 'Q8', metric: '0.139 mm (< 1% error)', dataset: 'cantilever_32.json' },
  { id: 'cook', name: "Cook's Tapered Plate", category: '2D Structural', element: 'Q8', metric: '13.68 mm reference match', dataset: 'cook_32.json' },
  { id: 'plate_hole', name: 'Plate with Circular Hole', category: '2D Structural', element: 'Q8 / ZZ', metric: '3.00x stress spike', dataset: 'plate_hole.json' },
  { id: 'lbracket', name: 'L-Bracket Sharp Corner', category: '2D Structural', element: 'Q4', metric: 'Corner stress peak captured', dataset: 'lbracket.json' },
  { id: 'thermal_cyl', name: '2D Thick Pipe (Heat + Pressure)', category: 'Thermoelastic', element: 'Q4', metric: 'Hoop + thermal validated', dataset: 'thermal_cylinder.json' },
  { id: 'cantilever_3d', name: '3D Bending Beam', category: '3D Brick', element: 'H8', metric: '0.174 mm (< 2% error)', dataset: 'cantilever_3d.json' },
  { id: 'plate_hole_3d', name: '3D Plate with Hole', category: '3D Brick', element: 'H8', metric: '3D stress spike captured', dataset: 'plate_hole_3d.json' },
  { id: 'lame_3d', name: '3D Thick Pipe Wall', category: '3D Brick', element: 'H8', metric: '< 3% vs exact formula', dataset: 'lame_3d.json' },
  { id: 'lug_bracket', name: 'Aircraft Attachment Bracket', category: 'Case Study', element: 'T10', metric: 'FoS 5.87x / Ktn 2.38x', dataset: 'lug_bracket.json' },
  { id: 'nozzle', name: 'Rocket Chamber Wall', category: 'Case Study', element: 'T10', metric: '0.037% Temp / 0.58% Stress err', dataset: 'nozzle_thermoelastic.json' },
  { id: 'modal', name: 'Beam Vibration Modes 1 to 3', category: 'Vibration', element: 'Q4', metric: '0.28% to 1.24% error', dataset: 'modal.json' },
  { id: 'nonlinear', name: 'Large-Deflection Beam', category: 'Nonlinear', element: 'Q4', metric: '-27.0 mm inward tip pull', dataset: 'nonlinear.json' },
  { id: 'contact', name: 'Touching Aluminum Block', category: 'Contact', element: 'Q4', metric: '1.5e-12% force balance err', dataset: 'contact.json' },
  { id: 't_1d', name: 'Flat Wall Heat Conduction', category: 'Thermal 2D', element: 'Q4', metric: 'Exact straight-line T(x)', dataset: 'thermal_1d.json' },
  { id: 't_annular', name: 'Curved Pipe Heat Conduction', category: 'Thermal 2D', element: 'Q4', metric: '< 1% vs exact curve', dataset: 'thermal_annular.json' },
  { id: 't_heatgen', name: 'Internal Heat Generation', category: 'Thermal 2D', element: 'Q4', metric: '< 2% vs exact peak', dataset: 'thermal_heat_gen.json' },
  { id: 't_fin', name: 'Air-Cooled Fin', category: 'Thermal 2D', element: 'Q4', metric: '< 3% vs exact curve', dataset: 'thermal_fin.json' },
  { id: 't_comp', name: 'Two-Metal & Thermal Bending', category: 'Thermal 2D', element: 'Q4', metric: '< 1% seam continuity', dataset: 'thermal_stress.json' },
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
      chapterLabel="Chapter 18 · Complete Report Card"
      title="20-Test Report Card, Solver Speed & Core Math"
      lead="All 20 accuracy benchmarks in one place, a speed comparison between our direct and multi-core solvers on large 3D models, and the core equations behind CrucibleFEA."
    >
      <ReportSection number="18.1" title="How Fast Does the Solver Scale?">
        <p>
          As 3D models grow from hundreds to tens of thousands of unknowns, a direct equation solver slows down
          rapidly because of memory fill-in. On 3D brick meshes up to 12,177 unknowns, CrucibleFEA's multi-core
          iterative solver (OpenMP PCG) scales nearly linearly and runs <strong>4.8x faster</strong> than the direct
          solver (270 ms vs. 1,302 ms).
        </p>
      </ReportSection>

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/scaling_loglog_speedup.png"
            alt="Log-log solver complexity scaling and OpenMP PCG speedup"
            figureNumber="Figure 18.1a"
            caption="Solve time vs. model size and speedup of the multi-core iterative solver over the direct solver."
          />
          <StaticFigure
            src="./assets/images/pub/vv_master_scorecard.png"
            alt="CrucibleFEA master verification accuracy scorecard"
            figureNumber="Figure 18.1b"
            caption="Accuracy report card across textbook, conservation, and vibration tests (all well under the 5% engineering target)."
          />
        </div>
      </WideBand>

      {scalingCases.length > 0 && (
        <BooktabsTable
          wide
          tableNumber="Table 18.1"
          caption="Measured 3D solver speed: direct matrix solver vs. multi-core iterative solver."
          columns={[
            { key: 'mesh', header: 'Mesh Grid', mono: true },
            { key: 'dofs', header: 'Unknowns', align: 'right', mono: true },
            { key: 'ldlt', header: 'Direct Solver (ms)', align: 'right', mono: true },
            { key: 'cg', header: 'Multi-Core PCG (ms)', align: 'right', mono: true },
            { key: 'iters', header: 'PCG Steps', align: 'right', mono: true },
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

      <ReportSection number="18.2" title="Complete 20-Benchmark Scorecard">
        <p>
          Table 18.2 lists all 20 verification benchmarks across 2D, 3D, heat, vibration, large bending, and contact
          physics. These study benchmarks were generated with the pinned v1.0.0 solver; current product verification
          counts live in the Validation landing. Click Inspect on any row to open that model in the live 3D viewer.
        </p>
      </ReportSection>

      <BooktabsTable
        wide
        tableNumber="Table 18.2"
        caption="Complete accuracy scorecard across all 20 CrucibleFEA benchmarks."
        columns={[
          { key: 'name', header: 'Test Case' },
          { key: 'category', header: 'Physics Area' },
          { key: 'element', header: 'Block Type', mono: true },
          { key: 'metric', header: 'Verified Result', mono: true },
          { key: 'action', header: '3D View', align: 'right' },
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

      <ReportSection number="18.3" title="Core Equations Behind the Solver">
        <p>
          For readers who want to see the underlying math, every virtual block's stiffness is integrated numerically
          before solving the global force-balance system and computing Von Mises stress (the combined stress used to
          predict metal bending):
        </p>
        <MathBlock
          tex={String.raw`\mathbf{K}^e = \int_{\Omega_e} \mathbf{B}^T \mathbf{D}\,\mathbf{B}\,d\Omega \approx \sum_{q=1}^{n_q} w_q\,\mathbf{B}(\boldsymbol{\xi}_q)^T \mathbf{D}\,\mathbf{B}(\boldsymbol{\xi}_q)\,|\det \mathbf{J}(\boldsymbol{\xi}_q)|`}
          eqNumber="18.1"
          caption="Block stiffness integration across 2D and 3D building blocks."
        />
        <MathBlock
          tex={String.raw`\mathbf{K}_{ff}\,\mathbf{u}_f = \mathbf{f}_f - \mathbf{K}_{fc}\,\bar{\mathbf{u}}_c, \qquad \sigma_{\text{vM}} = \sqrt{\frac{1}{2}\left[(\sigma_1-\sigma_2)^2 + (\sigma_2-\sigma_3)^2 + (\sigma_3-\sigma_1)^2\right]}`}
          eqNumber="18.2"
          caption="Solving for unknown displacements and combining 3D stresses into a single Von Mises yield check."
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
