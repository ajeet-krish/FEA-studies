import React, { useState } from 'react';
import {
  CartesianGrid,
  Legend,
  Line,
  LineChart,
  ReferenceLine,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  EditorialTabs,
  InteractivePlotFrame,
  MonographChapter,
  ReportSection,
  StaticFigure,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

type BendingTab = 'cantilever' | 'cook' | 'plate_hole';

const TAB_INFO: Record<BendingTab, { label: string; dataset: string; caption: string }> = {
  cantilever: {
    label: '6.1 Cantilever (Q4 vs Q8)',
    dataset: 'cantilever_32.json',
    caption: 'Q8 serendipity cantilever (849 nodes, 256 elements, 1,698 DOFs) under 1,000 N tip shear.',
  },
  cook: {
    label: "6.2 Cook's Membrane",
    dataset: 'cook_32.json',
    caption: "Cook's skewed tapered membrane (3,201 nodes, 1,024 Q8 elements) under distributed tip shear.",
  },
  plate_hole: {
    label: '6.3 Plate with Hole & ZZ Adaptivity',
    dataset: 'plate_hole.json',
    caption: 'Quarter-symmetry plate with circular hole (788 nodes, 241 Q8 elements) under 1.0 MPa tension.',
  },
};

export const BendingAdaptivityPage: React.FC = () => {
  const [tab, setTab] = useState<BendingTab>('cantilever');
  const { data: benchmarks } = useBenchmarksData();

  const cantConv = benchmarks?.cantilever_conv ?? [];
  const cookConv = benchmarks?.cook_conv ?? [];
  const adaptUniform = benchmarks?.plate_hole_adapt?.uniform ?? [];
  const adaptAdaptive = benchmarks?.plate_hole_adapt?.adaptive ?? [];

  const adaptChart = adaptUniform.map((u, idx) => ({
    step: `Step ${idx + 1}`,
    uniformNodes: u.nodes,
    uniformScf: Number(u.scf.toFixed(3)),
    adaptiveNodes: adaptAdaptive[idx]?.nodes ?? u.nodes,
    adaptiveScf: Number((adaptAdaptive[idx]?.scf ?? u.scf).toFixed(3)),
  }));

  return (
    <MonographChapter
      chapterLabel="Chapter 06 · 2D Element Formulations & Adaptivity"
      title="Bending, Shear Locking & Adaptive Refinement"
      lead="Comparative evaluation of bilinear Q4 and quadratic Q8 serendipity elements on bending-dominated benchmarks, paired with Zienkiewicz-Zhu Superconvergent Patch Recovery (SPR) adaptive h-refinement."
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
          figureNumber="Figure 6.1"
          caption={TAB_INFO[tab].caption}
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      {tab === 'cantilever' && (
        <>
          <ReportSection number="6.1" title="Q4 Shear Locking vs Q8 Quadratic Bending">
            <p>
              Standard 4-node bilinear quadrilaterals (Q4) with full 2x2 Gauss integration cannot represent pure
              bending curvature without inducing parasitic transverse shear strain, a phenomenon known as shear
              locking. On coarse meshes, Q4 elements under-predict tip deflection significantly.
            </p>
            <MathBlock
              tex={String.raw`\delta_{\text{EB}} = \frac{P L^3}{3 E I}, \qquad \delta_{\text{Timoshenko}} = \frac{P L^3}{3 E I} + \frac{P L}{\kappa G A}`}
              eqNumber="6.1"
              caption="Euler-Bernoulli and Timoshenko reference deflections (L = 1.0 m, H = 0.25 m, t = 0.01 m, E = 200 GPa, P = 1,000 N)."
            />
            <p>
              Switching to 8-node serendipity elements (Q8) with 3x3 Gauss integration introduces quadratic edge
              interpolation that captures linear bending stress and parabolic shear cleanly, converging to 0.139 mm
              tip deflection and 8.20 MPa peak bending stress on a 32x8 mesh.
            </p>
          </ReportSection>

          <WideBand>
            <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
              <StaticFigure
                src="./assets/images/cantilever/simulations/cantilever_stress_contour.png"
                alt="Static Matplotlib cantilever Von Mises stress contour"
                figureNumber="Figure 6.2a"
                caption="Static Matplotlib Von Mises stress contour for the cantilever beam."
              />
              {cantConv.length > 0 && (
                <InteractivePlotFrame
                  figureNumber="Figure 6.2b"
                  caption="Interactive mesh convergence of Q4 bilinear vs Q8 serendipity tip deflection (mm)."
                >
                  <div className="h-64 w-full">
                    <ResponsiveContainer width="100%" height="100%">
                      <LineChart data={cantConv} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                        <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                        <XAxis dataKey="mesh" tick={{ fontSize: 11 }} stroke="var(--ink-muted)" />
                        <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" mm" domain={[0.10, 0.145]} />
                        <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                        <Legend wrapperStyle={{ fontSize: 11 }} />
                        <ReferenceLine y={0.139} stroke="#141413" strokeDasharray="4 3" />
                        <Line type="monotone" dataKey="q4_disp_mm" name="Q4 Bilinear" stroke="#B83A2D" strokeWidth={2} />
                        <Line type="monotone" dataKey="q8_disp_mm" name="Q8 Serendipity" stroke="#1B4965" strokeWidth={2} />
                      </LineChart>
                    </ResponsiveContainer>
                  </div>
                </InteractivePlotFrame>
              )}
            </div>
          </WideBand>
        </>
      )}

      {tab === 'cook' && (
        <>
          <ReportSection number="6.2" title="Cook's Skewed Tapered Membrane">
            <p>
              Cook's membrane (48 mm span, 44 mm clamped left edge, 60 mm loaded right edge, E = 1.0 MPa, nu = 1/3)
              tests element robustness under simultaneous bending, shear, and skewed non-rectangular geometry. While Q4
              elements require fine meshes to overcome locking, the Q8 serendipity formulation converges rapidly to the
              13.68 mm plane-stress reference tip displacement.
            </p>
          </ReportSection>

          <WideBand>
            <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
              <StaticFigure
                src="./assets/images/cook/simulations/cook_stress_contour.png"
                alt="Static Matplotlib Cook's membrane stress contour"
                figureNumber="Figure 6.3a"
                caption="Static Matplotlib Von Mises contour on Cook's skewed membrane."
              />
              {cookConv.length > 0 && (
                <InteractivePlotFrame
                  figureNumber="Figure 6.3b"
                  caption="Interactive tip displacement convergence (mm) comparing Q4 and Q8 elements."
                >
                  <div className="h-64 w-full">
                    <ResponsiveContainer width="100%" height="100%">
                      <LineChart data={cookConv} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                        <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                        <XAxis dataKey="mesh" tick={{ fontSize: 11 }} stroke="var(--ink-muted)" />
                        <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" mm" domain={[11, 14.2]} />
                        <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                        <Legend wrapperStyle={{ fontSize: 11 }} />
                        <ReferenceLine y={13.68} stroke="#141413" strokeDasharray="4 3" />
                        <Line type="monotone" dataKey="q4_disp_mm" name="Q4 Bilinear" stroke="#B83A2D" strokeWidth={2} />
                        <Line type="monotone" dataKey="q8_disp_mm" name="Q8 Serendipity" stroke="#1B4965" strokeWidth={2} />
                      </LineChart>
                    </ResponsiveContainer>
                  </div>
                </InteractivePlotFrame>
              )}
            </div>
          </WideBand>
        </>
      )}

      {tab === 'plate_hole' && (
        <>
          <ReportSection number="6.3" title="Kirsch Stress Concentration & ZZ SPR Adaptivity">
            <p>
              An infinite plate with a circular hole under uniaxial tension exhibits an exact analytical stress
              concentration factor Kt = 3.00 at the transverse hole rim (theta = +/- 90 degrees). Using quarter-symmetry
              on a 2.0 m x 2.0 m domain with R = 0.5 m, CrucibleFEA computes both uniform Q8 solutions and adaptive
              red-green h-refined Q4 meshes driven by Zienkiewicz-Zhu Superconvergent Patch Recovery (SPR).
            </p>
            <MathBlock
              tex={String.raw`\sigma_\theta(r, \theta) = \frac{\sigma_\infty}{2}\left(1 + \frac{R^2}{r^2}\right) - \frac{\sigma_\infty}{2}\left(1 + \frac{3 R^4}{r^4}\right)\cos(2\theta), \qquad K_t = \frac{\sigma_{\max}}{\sigma_\infty} = 3`}
              eqNumber="6.2"
              caption="Kirsch analytical stress distribution around a circular hole under far-field uniaxial tension."
            />
          </ReportSection>

          <WideBand>
            <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
              <StaticFigure
                src="./assets/images/plate_hole/simulations/plate_hole_adaptive_mesh.png"
                alt="Static Matplotlib adaptive mesh refinement around circular hole"
                figureNumber="Figure 6.4a"
                caption="Zienkiewicz-Zhu adaptive h-refinement localizing element density around the high-gradient hole rim."
              />
              {adaptChart.length > 0 && (
                <InteractivePlotFrame
                  figureNumber="Figure 6.4b"
                  caption="Stress concentration factor (SCF) convergence toward Kt = 3.00: uniform Q4 vs ZZ adaptive Q4."
                >
                  <div className="h-64 w-full">
                    <ResponsiveContainer width="100%" height="100%">
                      <LineChart data={adaptChart} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                        <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                        <XAxis dataKey="step" tick={{ fontSize: 11 }} stroke="var(--ink-muted)" />
                        <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" domain={[1.8, 3.2]} />
                        <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                        <Legend wrapperStyle={{ fontSize: 11 }} />
                        <ReferenceLine y={3.0} stroke="#141413" strokeDasharray="4 3" />
                        <Line type="monotone" dataKey="uniformScf" name="Uniform Q4 SCF" stroke="#837E75" strokeWidth={2} />
                        <Line type="monotone" dataKey="adaptiveScf" name="ZZ Adaptive Q4 SCF" stroke="#1B4965" strokeWidth={2} />
                      </LineChart>
                    </ResponsiveContainer>
                  </div>
                </InteractivePlotFrame>
              )}
            </div>
          </WideBand>
        </>
      )}

      <BooktabsTable
        tableNumber="Table 6.1"
        caption="Summary of 2D bending, shear-distortion, and stress-concentration benchmarks."
        columns={[
          { key: 'bench', header: 'Benchmark' },
          { key: 'mesh', header: 'Mesh / Element', mono: true },
          { key: 'result', header: 'CrucibleFEA', align: 'right', mono: true },
          { key: 'ref', header: 'Analytical / Literature', align: 'right', mono: true },
        ]}
        rows={[
          { bench: 'Cantilever Beam', mesh: '32x8 Q8 (1,698 DOF)', result: '0.139 mm', ref: '0.139 mm (Timoshenko)' },
          { bench: "Cook's Membrane", mesh: '32x32 Q8 (6,402 DOF)', result: '13.68 mm', ref: '~13.68 mm (plane stress)' },
          { bench: 'Plate with Hole', mesh: 'Adaptive Q4 (2,396 DOF)', result: 'Kt = 2.91', ref: 'Kt = 3.00 (Kirsch)' },
        ]}
      />
    </MonographChapter>
  );
};
