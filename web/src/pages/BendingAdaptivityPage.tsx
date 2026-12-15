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

type BendingTab = 'cantilever' | 'cook' | 'plate_hole';

const TAB_INFO: Record<BendingTab, { label: string; dataset: string; caption: string }> = {
  cantilever: {
    label: '10.1 Bending Beam (Simple vs. Curved Blocks)',
    dataset: 'cantilever_32.json',
    caption: 'Curved 8-node beam (849 nodes, 256 blocks, 1,698 unknowns) holding a 1,000 N tip force.',
  },
  cook: {
    label: "10.2 Cook's Tapered Plate",
    dataset: 'cook_32.json',
    caption: "Cook's skewed, tapered plate (3,201 nodes, 1,024 curved blocks) under tip shear.",
  },
  plate_hole: {
    label: '10.3 Plate with Hole & Auto-Zooming Mesh',
    dataset: 'plate_hole.json',
    caption: 'Quarter-symmetry plate with circular hole (788 nodes, 241 curved blocks) under 1.0 MPa pull.',
  },
};

export const BendingAdaptivityPage: React.FC = () => {
  const [tab, setTab] = useState<BendingTab>('cantilever');

  return (
    <MonographChapter
      chapterLabel="Chapter 10 · Building-Block Accuracy"
      title="Accuracy Tests & Auto-Zooming Meshes"
      lead="How well do virtual building blocks capture real bending? Here we compare basic 4-corner blocks (which act artificially stiff) against curved 8-node blocks, and show how the software automatically zooms in around holes."
    >
      <EditorialTabs
        tabs={(Object.keys(TAB_INFO) as BendingTab[]).map((k) => ({
          key: k,
          label: TAB_INFO[k].label,
        }))}
        activeKey={tab}
        onChange={(k) => setTab(k as BendingTab)}
      />

      <WideBand>
        <FeaViewport
          datasetFile={TAB_INFO[tab].dataset}
          figureNumber="Figure 10.1"
          caption={TAB_INFO[tab].caption}
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      {tab === 'cantilever' && (
        <>
          <ReportSection number="10.1" title="Fixing Artificial Stiffness ('Shear Locking')">
            <p>
              Simple 4-corner square blocks (Q4) have straight edges, so they cannot curve smoothly when a beam bends.
              Instead, they waste energy fighting fake internal shearing, a classic bug called shear locking that makes
              coarse meshes act far too stiff.
            </p>
            <MathBlock
              tex={String.raw`\delta_{\text{EB}} = \frac{P L^3}{3 E I}, \qquad \delta_{\text{Timoshenko}} = \frac{P L^3}{3 E I} + \frac{P L}{\kappa G A}`}
              eqNumber="10.1"
              caption="Exact textbook beam deflection formulas used to verify bending accuracy (1.0 m steel beam, 1,000 N tip load)."
            />
            <p>
              Upgrading to 8-node curved blocks (Q8) lets every block edge bend smoothly like a parabola. On a 32x8
              grid, Q8 blocks match the exact 0.139 mm textbook deflection and 8.20 MPa peak stress.
            </p>
          </ReportSection>

          <WideBand>
            <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
              <StaticFigure
                src="./assets/images/cantilever/simulations/cantilever_principal_stress.png"
                alt="Static Matplotlib cantilever principal stress trajectories"
                figureNumber="Figure 10.2a"
                caption="Arrows showing how pulling forces along the top and squeezing forces along the bottom flow into the wall."
              />
              <StaticFigure
                src="./assets/images/pub/bending_convergence_loglog.png"
                alt="Q4 vs Q8 log-log cantilever and Cook convergence"
                figureNumber="Figure 10.2b"
                caption="Accuracy vs. mesh size: curved Q8 blocks hit the exact answer fast while simple Q4 blocks lag behind."
              />
            </div>
          </WideBand>
        </>
      )}

      {tab === 'cook' && (
        <>
          <ReportSection number="10.2" title="Cook's Skewed, Tapered Plate">
            <p>
              Cook's membrane is a famous slanted, tapered plate test that mixes bending, shearing, and angled block
              shapes all at once. While simple Q4 blocks need a huge mesh to overcome stiffness errors, curved Q8 blocks
              converge rapidly to the 13.68 mm textbook tip deflection.
            </p>
          </ReportSection>

          <WideBand>
            <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
              <StaticFigure
                src="./assets/images/cook/simulations/cook_stress_contour.png"
                alt="Static Matplotlib Cook's membrane stress contour"
                figureNumber="Figure 10.3a"
                caption="Stress map on Cook's tapered plate under upward tip shear."
              />
              <StaticFigure
                src="./assets/images/pub/bending_convergence_loglog.png"
                alt="Q4 vs Q8 convergence on Cantilever and Cook's membrane"
                figureNumber="Figure 10.3b"
                caption="Deflection convergence comparing simple Q4 blocks against curved Q8 blocks."
              />
            </div>
          </WideBand>
        </>
      )}

      {tab === 'plate_hole' && (
        <>
          <ReportSection number="10.3" title="Stress Spikes Around Holes & Auto-Refining Meshes">
            <p>
              Textbook math proves that a circular hole in a stretched plate multiplies local stress by exactly 3.00x at
              the left and right edges of the hole. Instead of making the whole mesh tiny everywhere, CrucibleFEA uses
              an error estimator (Zienkiewicz-Zhu SPR) to automatically split blocks only around the high-stress hole
              rim.
            </p>
            <MathBlock
              tex={String.raw`\sigma_\theta(r, \theta) = \frac{\sigma_\infty}{2}\left(1 + \frac{R^2}{r^2}\right) - \frac{\sigma_\infty}{2}\left(1 + \frac{3 R^4}{r^4}\right)\cos(2\theta), \qquad K_t = \frac{\sigma_{\max}}{\sigma_\infty} = 3`}
              eqNumber="10.2"
              caption="Kirsch textbook formula showing why stress triples at the edge of a circular hole."
            />
          </ReportSection>

          <WideBand>
            <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
              <StaticFigure
                src="./assets/images/plate_hole/simulations/plate_hole_adaptive_mesh.png"
                alt="Static Matplotlib adaptive mesh refinement around circular hole"
                figureNumber="Figure 10.4a"
                caption="Auto-zooming mesh: the solver places tiny blocks right where stress spikes around the hole while keeping outer regions coarse."
              />
              <StaticFigure
                src="./assets/images/pub/plate_hole_scf_dofs.png"
                alt="SCF convergence vs total mesh nodes"
                figureNumber="Figure 10.4b"
                caption="Convergence toward the exact 3.00x textbook stress spike: uniform mesh vs. auto-zooming adaptive mesh."
              />
            </div>
          </WideBand>
        </>
      )}

      <BooktabsTable
        tableNumber="Table 10.1"
        caption="Summary of bending and hole-stress accuracy tests."
        columns={[
          { key: 'bench', header: 'Test Case' },
          { key: 'mesh', header: 'Mesh / Block Type', mono: true },
          { key: 'result', header: 'CrucibleFEA', align: 'right', mono: true },
          { key: 'ref', header: 'Textbook Reference', align: 'right', mono: true },
        ]}
        rows={[
          { bench: 'Bending Beam', mesh: '32x8 Q8 (1,698 unknowns)', result: '0.139 mm', ref: '0.139 mm (exact)' },
          { bench: "Cook's Tapered Plate", mesh: '32x32 Q8 (6,402 unknowns)', result: '13.68 mm', ref: '~13.68 mm (reference)' },
          { bench: 'Plate with Hole', mesh: 'Auto-Refined Q4 (2,396 unknowns)', result: 'Kt = 2.91x', ref: 'Kt = 3.00x (Kirsch)' },
        ]}
      />
    </MonographChapter>
  );
};
