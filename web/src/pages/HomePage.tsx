import React from 'react';
import { Link } from 'react-router-dom';
import { ArrowRight } from 'lucide-react';
import { FeaViewport } from '../components/FeaViewport';
import { BooktabsTable, MarginNote, MonographChapter, ReportSection, WideBand } from '../components/ReportPrimitives';
import { NAV_ITEMS } from '../lib/navItems';

export const HomePage: React.FC = () => {
  const chapters = NAV_ITEMS.filter((item) => item.chapter !== '00');

  return (
    <MonographChapter
      chapterLabel="Project Overview & Interactive Report"
      title="CrucibleFEA: A From-Scratch 2D & 3D Physics Simulator"
      lead="How do aerospace and robotics engineers make sure a rocket engine, satellite mount, or robot joint will not crack, overheat, or shake apart before building it? CrucibleFEA answers those questions from first principles in C++20."
    >
      <ReportSection number="0.1" title="What Is Finite Element Analysis (FEA)?">
        <MarginNote label="Solver Pedigree">
          Header-only C++20 core compiled to static library crucible_fea, backed by 82 Google Tests and Eigen3 / OpenMP.
        </MarginNote>
        <p>
          Imagine trying to predict where a complex metal bracket will bend or break. Instead of guessing, Finite
          Element Analysis (FEA) slices a 3D CAD model into thousands of tiny virtual building blocks (called elements)
          and solves physics equations across all of them at once. The result is a color-coded map showing exact
          temperatures, forces, and weak spots before a single piece of metal is machined.
        </p>
        <p>
          Commercial engineering software normally hides all of this math behind a black box. CrucibleFEA was written
          from scratch in C++20 to build and verify every step of the simulation pipeline directly: reading 3D CAD
          geometry, solving structural, thermal, and vibration physics, and exporting interactive 3D models right into
          your browser.
        </p>
      </ReportSection>

      <ReportSection number="0.2" title="How the Simulator Works">
        <p>
          At its core, CrucibleFEA breaks a 3D part into curved 10-node pyramid blocks (called quadratic tetrahedra)
          that hug round holes and curved surfaces accurately. For each block, the program computes how stiff it is,
          how easily heat flows through it, or how heavy it is, and stitches all of those blocks into one large system
          of equations.
        </p>
        <p>
          Because a detailed 3D part can easily have 30,000 to 90,000+ unknowns, the solver stores only non-zero
          connections in memory and solves them using either a high-precision direct matrix solver (Eigen{' '}
          <code className="text-xs">SimplicialLDLT</code>) or a multi-core iterative solver (OpenMP PCG).
        </p>
      </ReportSection>

      <ReportSection number="0.3" title="Proven Against 20 Textbook Benchmarks">
        <p>
          Before trusting a custom simulator on real rocket or spacecraft hardware, you have to prove the math is right.
          Every capability in CrucibleFEA is checked against 20 closed-form textbook problems and 77 automated unit
          tests, covering bending beams, heat conduction, natural vibration speeds, heavy large-deflection bending, and
          touching surfaces.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="lug_bracket.json"
          figureNumber="Figure 0.1"
          caption="Interactive 3D view of an aircraft aluminum bracket holding a 1.5-ton pull (15 kN). Drag to rotate, scroll to zoom, hover over any spot to read the exact stress, or slice through the part with the Z-clip slider."
          heightClass="h-[440px] sm:h-[500px]"
          defaultField="von_mises"
          defaultColormap="turbo"
          heroMode
        />
      </WideBand>

      <ReportSection number="0.4" title="Explore the Chapters">
        <p>
          Chapters 01 to 06 showcase real 3D aerospace, spacecraft, and robotics hardware studies. Chapters 07 to 12
          walk through the vibration, large-bending, contact, and accuracy tests that prove the solver works.
        </p>
      </ReportSection>

      <BooktabsTable
        wide
        tableNumber="Table 0.1"
        caption="Complete guide to CrucibleFEA hardware case studies and accuracy benchmarks."
        columns={[
          { key: 'ch', header: 'Chapter', mono: true },
          { key: 'title', header: 'Topic' },
          { key: 'scope', header: 'Plain-English Summary' },
          { key: 'link', header: 'Report', align: 'right' },
        ]}
        rows={chapters.map((item) => ({
          ch: item.chapter,
          title: (
            <Link
              to={item.path}
              className="font-serif-body text-sm font-semibold text-[var(--ink-primary)] hover:text-[var(--accent-blueprint)] hover:underline"
            >
              {item.label}
            </Link>
          ),
          scope: item.summary,
          link: (
            <Link
              to={item.path}
              className="inline-flex items-center gap-1 font-mono text-xs text-[var(--accent-blueprint)] hover:underline"
            >
              <span>Read</span>
              <ArrowRight className="h-3 w-3" />
            </Link>
          ),
        }))}
      />
    </MonographChapter>
  );
};
