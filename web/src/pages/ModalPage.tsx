import React, { useState } from 'react';
import {
  Bar,
  BarChart,
  CartesianGrid,
  Legend,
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

export const ModalPage: React.FC = () => {
  const [modeIdx, setModeIdx] = useState(0);
  const { data: benchmarks } = useBenchmarksData();

  const f = benchmarks?.modal.frequencies_hz ?? [41.4057, 257.81, 715.673];
  const eb = benchmarks?.modal.analytical_eb_hz ?? [40.8995, 256.31, 717.683];

  const chartData = [0, 1, 2].map((i) => ({
    mode: `Mode ${i + 1}`,
    fea: Number(f[i].toFixed(2)),
    analytical: Number(eb[i].toFixed(2)),
    errPct: `${((Math.abs(f[i] - eb[i]) / eb[i]) * 100).toFixed(2)}%`,
  }));

  return (
    <MonographChapter
      chapterLabel="Chapter 03 · Structural Dynamics"
      title="Modal Eigenvalue Analysis"
      lead="Extraction of natural bending frequencies and mode shapes for a slender cantilever beam using consistent Q4 mass matrices, symmetric Dirichlet elimination, and M-orthonormalized subspace iteration."
    >
      <ReportSection number="3.1" title="Free-Vibration Formulation & Subspace Iteration">
        <p>
          Accurate modal extraction requires preserving symmetry and positive definiteness of both the stiffness and
          mass operators on the free degrees of freedom. CrucibleFEA eliminates constrained boundary DOFs directly
          to form reduced matrices K_ff and M_ff, avoiding the spurious artificial modes that occur when large
          penalty stiffnesses are added alongside mass terms.
        </p>
        <MathBlock
          tex={String.raw`\mathbf{K}_{ff}\,\boldsymbol{\phi}_i = \omega_i^2\,\mathbf{M}_{ff}\,\boldsymbol{\phi}_i, \qquad f_i = \frac{\omega_i}{2\pi}`}
          eqNumber="3.1"
          caption="Generalized structural eigenvalue problem solved via Cholesky-shifted inverse iteration, M-orthonormalization, and Jacobi Rayleigh-Ritz projection."
        />
        <p>
          Consistent mass matrices are integrated using 2x2 Gauss quadrature over a 24x2 Q4 steel cantilever
          (L = 1.0 m, H = 0.05 m, t = 0.01 m, E = 200 GPa, rho = 7,800 kg/m^3).
        </p>
      </ReportSection>

      <EditorialTabs
        tabs={[0, 1, 2].map((idx) => ({
          key: String(idx),
          label: `Mode ${idx + 1} (${f[idx].toFixed(2)} Hz)`,
        }))}
        activeKey={String(modeIdx)}
        onChange={(k) => setModeIdx(Number(k))}
      />

      <WideBand>
        <FeaViewport
          datasetFile="modal.json"
          figureNumber="Figure 3.1"
          caption={`Interactive Mode ${modeIdx + 1} shape (${f[modeIdx].toFixed(2)} Hz). Press Play in the lower instrument bar to animate harmonic oscillation.`}
          defaultField={`mode_${modeIdx}` as 'mode_0' | 'mode_1' | 'mode_2'}
          defaultColormap="viridis"
          externalModeIndex={modeIdx}
        />
      </WideBand>

      <ReportSection number="3.2" title="Euler-Bernoulli Comparison & Discussion">
        <p>
          As summarized in Table 3.1, the first three bending frequencies agree closely with continuous Euler-Bernoulli
          beam theory, with relative errors of 1.24%, 0.58%, and 0.28% respectively. Slight stiffening relative to
          thin-beam theory in Mode 1 reflects 2D plane-stress membrane behavior, while higher modes track analytical
          curvature cleanly.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 3.1"
        caption="Natural frequencies of the steel cantilever compared with Euler-Bernoulli analytical eigenvalues."
        columns={[
          { key: 'mode', header: 'Bending Mode' },
          { key: 'fea', header: 'CrucibleFEA (Hz)', align: 'right', mono: true },
          { key: 'eb', header: 'Euler-Bernoulli (Hz)', align: 'right', mono: true },
          { key: 'err', header: 'Relative Error', align: 'right', mono: true },
        ]}
        rows={chartData.map((r) => ({
          mode: r.mode,
          fea: r.fea.toFixed(2),
          eb: r.analytical.toFixed(2),
          err: r.errPct,
        }))}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/modal/simulations/modal_modes.png"
            alt="Static Matplotlib mode shapes and frequency comparison"
            figureNumber="Figure 3.2a"
            caption="Static Matplotlib visualization of the first three cantilever bending mode shapes."
          />
          <InteractivePlotFrame
            figureNumber="Figure 3.2b"
            caption="Interactive comparison of CrucibleFEA and Euler-Bernoulli natural frequencies (Hz)."
          >
            <div className="h-64 w-full">
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={chartData} margin={{ top: 8, right: 12, left: 0, bottom: 4 }}>
                  <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                  <XAxis dataKey="mode" tick={{ fontSize: 11 }} stroke="var(--ink-muted)" />
                  <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" Hz" />
                  <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                  <Legend wrapperStyle={{ fontSize: 11 }} />
                  <Bar dataKey="analytical" name="Euler-Bernoulli (Hz)" fill="#837E75" />
                  <Bar dataKey="fea" name="CrucibleFEA (Hz)" fill="#1B4965" />
                </BarChart>
              </ResponsiveContainer>
            </div>
          </InteractivePlotFrame>
        </div>
      </WideBand>
    </MonographChapter>
  );
};
