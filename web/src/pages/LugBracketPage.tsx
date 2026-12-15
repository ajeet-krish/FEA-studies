import React from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  MarginNote,
  MonographChapter,
  ReportSection,
  StaticFigure,
  StudyMetadataStrip,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

export const LugBracketPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const lug = benchmarks?.lug_bracket;

  const maxVm = lug?.max_von_mises_mpa ? `${Number(lug.max_von_mises_mpa).toFixed(2)} MPa` : '85.64 MPa';
  const fos = lug?.fos_yield ? Number(lug.fos_yield).toFixed(2) : '5.87';
  const ktn = lug?.k_tn ? Number(lug.k_tn).toFixed(2) : '2.38';
  const dofs = lug?.dof ? Number(lug.dof).toLocaleString() : '8,664';
  const solveMs = lug?.solve_ms ? `${Number(lug.solve_ms).toFixed(1)} ms` : '1,420.0 ms';

  return (
    <MonographChapter
      chapterLabel="Chapter 01 · Case Study 1"
      title="Aircraft Attachment Bracket (7075-T6 Lug)"
      lead="How much force can an aerospace aluminum bracket carry before it permanently bends? This 3D simulation tests a bolted clevis lug pulling a 1.5-ton load through a steel pin."
    >
      <StudyMetadataStrip
        cadFile="lug_bracket.step"
        driverFile="main_lug_bracket.cpp"
        meshSummary="2,888 nodes · 1,452 T10 · 8,664 DOFs"
        solverSummary="Eigen SimplicialLDLT"
      />
      <ReportSection number="1.1" title="What This Part Is & Why It Matters">
        <MarginNote label="Allowable">
          Al 7075-T6: E = 71.7 GPa, nu = 0.33, Sy = 503 MPa.
        </MarginNote>
        <p>
          Attachment lugs are the metal "ears" on aircraft wings, landing gear, and spacecraft frames that connect heavy
          beams together using a steel pin. Because force has to flow around a circular hole, stress piles up along the
          thin side walls of the hole, just like how a sheet of paper tears much more easily once you cut a small notch
          in it.
        </p>
        <p>
          To measure that stress spike accurately without using a supercomputer, CrucibleFEA imports the 3D bracket
          shape (<code className="text-xs">lug_bracket.geo</code>) and divides it into 1,452 curved 3D pyramid blocks
          ({dofs} total unknowns). The flat bottom base is bolted solid while the pin hole carries a 15.0 kN upward
          pull (roughly 3,370 lbs, or the weight of a compact car).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="lug_bracket.json"
          figureNumber="Figure 1.1"
          caption="Interactive 3D view of stress inside the aluminum bracket. Notice the red hotspots on the left and right sides of the pin hole where the metal carries the highest tension."
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="1.2" title="Modeling Realistic Pin Contact">
        <p>
          In real hardware, a steel pin does not pull on a single microscopic point; it presses smoothly across the top
          half of the hole, pushing hardest at the very top and tapering off to zero at the sides. CrucibleFEA models
          this smooth, cosine-shaped pressure curve across the curved surface triangles of the hole:
        </p>
        <MathBlock
          tex={String.raw`p(\theta) = p_0 \cos(\theta), \qquad p_0 = \frac{4 F}{\pi D t}, \qquad \theta \in \left[-\frac{\pi}{2}, \frac{\pi}{2}\right]`}
          eqNumber="1.1"
          caption="Smooth pin pressure distribution across the upper half of the 30 mm hole under a 15,000 N (1.5-ton) pull."
        />
        <p>
          Integrating this smooth pressure over every curved surface triangle guarantees that the total upward force
          matches 15.0 kN exactly, without creating artificial numerical spikes.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 1.1"
        caption="Material choice, model size, and test setup for the aluminum bracket."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Aerospace Alloy', val: 'Aluminum 7075-T6 (Strength limit = 503 MPa)' },
          { param: '3D Block Type', val: 'Curved 10-node tetrahedra (T10)' },
          { param: 'Model Detail', val: `2,888 nodes / 1,452 blocks (${dofs} unknowns)` },
          { param: 'Applied Pull Force', val: '15.0 kN (about 3,370 lbs on pin hole)' },
          { param: 'Solver Time', val: `Eigen SimplicialLDLT (${solveMs})` },
        ]}
      />

      <ReportSection number="1.3" title="What the Simulation Found">
        <p>
          Peak stress reaches <strong>{maxVm}</strong> symmetrically on the left and right sides of the pin hole.
          Comparing that peak to the average stress across the metal gives a stress concentration factor of{' '}
          <strong>{ktn}x</strong>, which lines up closely with published aerospace design handbooks.
        </p>
        <p>
          Because 7075-T6 aluminum does not permanently bend until stress reaches 503 MPa, this bracket achieves a{' '}
          <strong>Factor of Safety of {fos}x</strong>. In plain terms, it can hold nearly six times its rated load
          before permanent deformation begins.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 1.2"
        caption="Key structural results and safety margin summary."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Peak Stress (Von Mises)', value: maxVm, notes: 'Highest combined stress at the hole sides' },
          { metric: 'Stress Concentration (Ktn)', value: `${ktn}x`, notes: 'Hole edge is 2.38x higher than average stress' },
          { metric: 'Safety Margin (Factor of Safety)', value: `${fos}x`, notes: 'Nearly 6x margin below the 503 MPa bending limit' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/lug_contour_fields.png"
          alt="3D isometric Von Mises stress and total displacement contours on the aerospace lug bracket"
          figureNumber="Figure 1.2"
          caption="3D isometric surface contours of Von Mises stress (85.7 MPa peak at pin bore) and total deflection (0.049 mm) under 15 kN pull."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/lug_bore_circumferential.png"
            alt="Circumferential hoop and Von Mises stress around the 20 mm pin bore"
            figureNumber="Figure 1.3"
            caption="Angular stress profile around the loaded pin bore, showing symmetric peaks at 90 and 270 degrees (Ktn = 2.38x)."
          />
          <StaticFigure
            src="./assets/images/pub/lug_ligament_scl.png"
            alt="Net-section ligament stress classification line and ASME linearization"
            figureNumber="Figure 1.4"
            caption="Through-ligament Stress Classification Line decomposing total bore stress into membrane and bending components."
          />
        </div>
        <StaticFigure
          src="./assets/images/pub/lug_fatigue_goodman.png"
          alt="Al 7075-T6 Modified Goodman fatigue envelope and Bruhn lug failure-mode margins"
          figureNumber="Figure 1.5"
          caption="Al 7075-T6 Modified Goodman infinite-life fatigue check (2.90x fatigue margin) and Bruhn failure-mode comparison."
        />
      </WideBand>
    </MonographChapter>
  );
};
