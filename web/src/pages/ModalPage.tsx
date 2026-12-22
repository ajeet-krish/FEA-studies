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
      chapterLabel="Chapter 13 · Vibration & Resonance"
      title="Natural Vibration & Resonance (Modal Analysis)"
      lead="Every solid object has natural frequencies where it loves to shake, just like a guitar string or a tuning fork. If a rocket engine or drone motor shakes at that same frequency, the part can break. Here we verify how accurately CrucibleFEA predicts those vibration speeds."
    >
      <ReportSection number="13.1" title="How the Simulator Finds Vibration Frequencies">
        <p>
          To predict how a beam vibrates, the simulator balances its stiffness (how hard it resists bending) against its
          mass (how heavy it is). CrucibleFEA locks down the clamped wall nodes cleanly before computing mass and
          stiffness, which prevents fake "ghost" vibrations from appearing in the results.
        </p>
        <MathBlock
          tex={String.raw`\mathbf{K}_{ff}\,\boldsymbol{\phi}_i = \omega_i^2\,\mathbf{M}_{ff}\,\boldsymbol{\phi}_i, \qquad f_i = \frac{\omega_i}{2\pi}`}
          eqNumber="13.1"
          caption="Standard vibration equation solved for the natural frequencies (in Hz) and bending shapes of a 1-meter steel diving board."
        />
        <p>
          The test model is a 1.0 m long, 50 mm tall steel beam divided into 24x2 square blocks, clamped on its left
          end and free to swing on the right.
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
          figureNumber="Figure 13.1"
          caption={`Interactive Mode ${modeIdx + 1} bending shape (${f[modeIdx].toFixed(2)} Hz). Press Play in the bottom bar to watch the beam oscillate.`}
          defaultField={`mode_${modeIdx}` as 'mode_0' | 'mode_1' | 'mode_2'}
          defaultColormap="viridis"
          externalModeIndex={modeIdx}
        />
      </WideBand>

      <ReportSection number="13.2" title="Matching Textbook Vibration Formulas">
        <p>
          Table 13.1 compares CrucibleFEA against the classic Euler-Bernoulli textbook beam formula. Across the first
          three bending shapes (simple flap, S-curve, and triple-wave), the simulator matches textbook math within{' '}
          <strong>1.24%, 0.58%, and 0.28%</strong>.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 13.1"
        caption="Predicted vibration frequencies vs. exact textbook beam theory."
        columns={[
          { key: 'mode', header: 'Vibration Shape' },
          { key: 'fea', header: 'CrucibleFEA (Hz)', align: 'right', mono: true },
          { key: 'eb', header: 'Textbook (Hz)', align: 'right', mono: true },
          { key: 'err', header: 'Difference', align: 'right', mono: true },
        ]}
        rows={chartData.map((r) => ({
          mode: r.mode,
          fea: r.fea.toFixed(2),
          eb: r.analytical.toFixed(2),
          err: r.errPct,
        }))}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/modal_shapes_validation.png"
          alt="Normalized centerline mode shapes vs Euler-Bernoulli theory"
          figureNumber="Figure 13.2"
          caption="Centerline vibration curves from CrucibleFEA laid directly over the exact textbook curves, plus percentage errors."
        />
        <div className="pt-4">
          <StaticFigure
            src="./assets/images/modal/simulations/modal_modes.png"
            alt="Static Matplotlib mode shapes and frequency comparison"
            figureNumber="Figure 13.3"
            caption="Full 2D deformed shapes for the first three bending modes of the steel beam."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};
