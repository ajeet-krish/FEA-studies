import React from 'react';
import { Link } from 'react-router-dom';
import { ArrowRight } from 'lucide-react';
import { FeaViewport } from '../components/FeaViewport';
import { BooktabsTable, MonographChapter, ReportSection, WideBand } from '../components/ReportPrimitives';
import { NAV_ITEMS } from '../lib/navItems';

export const HomePage: React.FC = () => {
  const chapters = NAV_ITEMS.filter((item) => item.chapter !== '00');

  return (
    <MonographChapter
      chapterLabel="Technical Verification & Case Study Monograph"
      title="CrucibleFEA: C++ 2D/3D Structural, Thermal, & Modal Finite Element Solver"
      lead="A first-principles C++20 finite element engine covering 2D/3D linear elasticity, steady-state thermal conduction, coupled thermoelasticity, consistent-mass modal dynamics, Total Lagrangian geometric nonlinearity, and active-set contact."
    >
      <ReportSection number="0.1" title="Motivation & Engineering Scope">
        <p>
          Commercial finite element packages often obscure the numerical decisions that govern accuracy: element
          integration order, locking behavior under bending, Dirichlet boundary enforcement, and the conditioning of
          assembled sparse systems. CrucibleFEA was built from scratch in C++20 to expose and verify every stage of
          the finite element pipeline on real mechanical and aerospace problems.
        </p>
        <p>
          Rather than stopping at simple academic scripts, the solver is structured as a reusable static library
          (<code className="text-xs">crucible_fea</code>) with a unified command-line runner, OpenCASCADE parametric
          CAD ingestion via Gmsh v4.1, and ParaView VTK (<code className="text-xs">.vtu</code>) as well as browser
          WebGL postprocessing.
        </p>
      </ReportSection>

      <ReportSection number="0.2" title="Architecture & Design Process">
        <p>
          The solver follows a strict separation between element physics, sparse linear algebra, and boundary
          condition enforcement. Element stiffness matrices are integrated via Gauss quadrature (2x2 for Q4, 3x3 for
          Q8, 2x2x2 for H8, and 4-point Keast quadrature for quadratic T10 tetrahedra) and accumulated in COO triplet
          form before compression into Compressed Sparse Row (CSR) format.
        </p>
        <p>
          Essential boundary conditions are applied by symmetric row-and-column elimination rather than penalty
          approximations whenever symmetric positive definiteness is required, enabling exact Eigen{' '}
          <code className="text-xs">SimplicialLDLT</code> factorization for medium models alongside OpenMP-parallelized
          Jacobi-preconditioned Conjugate Gradient (PCG) for larger 3D meshes.
        </p>
      </ReportSection>

      <ReportSection number="0.3" title="Verification Philosophy & Case Progression">
        <p>
          Every solver capability is verified against closed-form analytical solutions before being applied to
          three-dimensional engineering hardware. The monograph progresses from fundamental patch and bending
          benchmarks (Q4 vs. Q8 shear locking, Cook's membrane, Kirsch stress concentration, and Zienkiewicz-Zhu
          adaptive refinement) through thermal and nonlinear mechanics up to 3D quadratic-tetrahedral aerospace
          components.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="lug_bracket.json"
          figureNumber="Figure 0.1"
          caption="Interactive 3D quadratic tetrahedral (T10) stress field for the 7075-T6 aerospace clevis lug bracket under a 15 kN cosine bearing load. Drag to orbit, scroll to zoom, hover to probe nodal stress, or switch to the Z-clip plane."
          heightClass="h-[440px] sm:h-[500px]"
          defaultField="von_mises"
          defaultColormap="turbo"
          heroMode
        />
      </WideBand>

      <ReportSection number="0.4" title="Monograph Contents">
        <p>
          Each chapter below presents the governing weak form, boundary conditions, mesh discretization, static
          publication plots, analytical comparison tables, and an interactive WebGL specimen viewer.
        </p>
      </ReportSection>

      <BooktabsTable
        wide
        tableNumber="Table 0.1"
        caption="Chapter index of CrucibleFEA engineering case studies and verification benchmarks."
        columns={[
          { key: 'ch', header: 'Chapter', mono: true },
          { key: 'title', header: 'Study Title' },
          { key: 'scope', header: 'Formulation & Scope' },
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
