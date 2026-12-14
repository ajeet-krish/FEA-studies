import React from 'react';
import { Link } from 'react-router-dom';
import { ArrowRight, Box, Cpu, Flame, Layers, ShieldCheck } from 'lucide-react';
import { FeaViewport } from '../components/FeaViewport';
import { KpiGrid, StatusBadge } from '../components/ReportPrimitives';

const CASE_CARDS = [
  {
    path: '/lug-bracket',
    badge: '3D T10 · 7075-T6',
    title: 'Aerospace Clevis Lug Bracket',
    metric: 'FoS 5.87 · Ktn 2.38',
    desc: 'OpenCASCADE STEP CAD meshed in Gmsh with quadratic T10 tetrahedra under 15 kN cosine bearing pressure.',
  },
  {
    path: '/nozzle-thermoelastic',
    badge: '3D Coupled · Inconel 718',
    title: 'Rocket Chamber Thermoelasticity',
    metric: '0.037% T err · 0.58% Hoop L2',
    desc: 'Coupled 3D steady conduction and internal pressure validated against Lame and Timoshenko-Goodier.',
  },
  {
    path: '/modal',
    badge: 'Dynamics · Subspace',
    title: 'Cantilever Modal Analysis',
    metric: '0.28% to 1.24% vs E-B',
    desc: 'Consistent mass matrix, Dirichlet elimination, and M-orthonormalized subspace iteration for modes 1 to 3.',
  },
  {
    path: '/nonlinear',
    badge: 'Total Lagrangian · NR',
    title: 'Large-Deflection Nonlinearity',
    metric: '-27.0 mm Foreshortening',
    desc: 'Green-Lagrange finite strain with Newton-Raphson equilibrium capturing axial stiffening and shortening.',
  },
  {
    path: '/contact',
    badge: 'Active-Set · Penalty',
    title: 'Frictionless Contact Mechanics',
    metric: '1.5e-12% Eq. Error',
    desc: 'Crowned block on rigid foundation with active-set convergence in 5 iterations and sub-micron penetration.',
  },
  {
    path: '/bending-adaptivity',
    badge: 'Q4 vs Q8 · ZZ SPR',
    title: 'Bending, Shear Locking & Adaptivity',
    metric: 'SCF 3.00 · 10x DOF Savings',
    desc: 'Cantilever Q4 vs Q8 convergence, Cook membrane locking, and Zienkiewicz-Zhu adaptive h-refinement.',
  },
  {
    path: '/thermal-suite',
    badge: '6 Benchmarks · Steady 2D',
    title: 'Thermal & Thermoelastic V&V Suite',
    metric: '< 0.5% Analytical Error',
    desc: '1D conduction, annular cylinder, heat generation, convective fin, composite wall, and thermal bending.',
  },
  {
    path: '/verification',
    badge: '20 Cases · OpenMP + Eigen',
    title: 'V&V Matrix, Scaling & Theory',
    metric: '74 / 74 GTests Passing',
    desc: 'Complete verification matrix with interactive 3D/2D inspection, Eigen LDLT vs OpenMP CG scaling, and KaTeX theory.',
  },
];

export const HomePage: React.FC = () => {
  return (
    <div className="space-y-12">
      {/* Split Hero above the fold */}
      <section className="grid grid-cols-1 gap-8 lg:grid-cols-12 lg:items-center min-h-[calc(100vh-8.5rem)]">
        <div className="space-y-6 lg:col-span-6">
          <div className="inline-flex items-center gap-2 rounded-full border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-3 py-1 text-xs">
            <StatusBadge label="C++20 · OpenMP · Eigen3" tone="info" />
            <span className="font-mono text-[var(--text-secondary)]">74 / 74 Google Tests</span>
          </div>

          <div className="space-y-3">
            <h1 className="text-3xl font-semibold tracking-tight text-[var(--text-primary)] sm:text-4xl lg:text-[2.65rem] lg:leading-[1.12]">
              CrucibleFEA: C++ 2D/3D Structural, Thermal, &amp; Modal Finite Element Solver
            </h1>
            <p className="max-w-xl text-sm leading-relaxed text-[var(--text-secondary)] sm:text-base">
              Header-focused C++20 finite element engine built from first principles: Q4/Q8 2D elements, H8/T10 3D
              elements, Gmsh v4.1 CAD import, coupled thermoelasticity, consistent-mass modal subspace iteration,
              Total Lagrangian nonlinearity, and active-set contact.
            </p>
          </div>

          <KpiGrid
            cols={2}
            items={[
              { label: 'Unit & V&V Suite', value: '74 / 74', detail: 'Google Test cases passing', accent: 'emerald' },
              { label: '3D Thermal Accuracy', value: '0.037%', detail: 'Max error vs analytical log T(r)', accent: 'primary' },
              { label: 'Modal Bending', value: '0.28%', detail: 'Mode 3 vs Euler-Bernoulli', accent: 'amber' },
              { label: 'Peak Problem Size', value: '12,177 DOF', detail: 'Eigen LDLT & OpenMP PCG', accent: 'neutral' },
            ]}
          />

          <div className="flex flex-wrap items-center gap-3 pt-1">
            <Link
              to="/lug-bracket"
              className="inline-flex items-center gap-2 rounded-lg bg-[var(--accent-primary)] px-4 py-2.5 text-xs font-semibold text-white shadow-xs transition hover:opacity-95 active:scale-[0.98]"
            >
              <span>Explore 3D Lug Bracket</span>
              <ArrowRight className="h-3.5 w-3.5" />
            </Link>
            <Link
              to="/verification"
              className="inline-flex items-center gap-2 rounded-lg border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-4 py-2.5 text-xs font-semibold text-[var(--text-primary)] transition hover:bg-[var(--bg-subtle)] active:scale-[0.98]"
            >
              <ShieldCheck className="h-3.5 w-3.5 text-[var(--status-pass)]" />
              <span>Open 20-Case V&amp;V Matrix</span>
            </Link>
          </div>
        </div>

        <div className="lg:col-span-6">
          <FeaViewport
            datasetFile="lug_bracket.json"
            title="Live 3D T10 Specimen · 7075-T6 Clevis Lug"
            heightClass="h-[420px] sm:h-[480px] lg:h-[520px]"
            defaultField="von_mises"
            defaultColormap="turbo"
            heroMode
          />
        </div>
      </section>

      {/* Solver Architecture Strip */}
      <section className="grid grid-cols-1 gap-4 sm:grid-cols-2 lg:grid-cols-4">
        {[
          {
            icon: <Box className="h-4 w-4 text-[var(--accent-primary)]" />,
            title: '2D & 3D Element Library',
            text: 'Bar2, Q4, Q8 serendipity, T4, H8 trilinear hex, and quadratic T10 tetrahedra with Gmsh v4.1 import.',
          },
          {
            icon: <Flame className="h-4 w-4 text-[var(--accent-secondary)]" />,
            title: 'Coupled Thermoelasticity',
            text: 'Steady conduction, Robin convection, heat flux, and thermal strain load vectors across 2D and 3D.',
          },
          {
            icon: <Cpu className="h-4 w-4 text-[var(--status-pass)]" />,
            title: 'Eigen LDLT & OpenMP PCG',
            text: 'Symmetric Dirichlet elimination, CSR sparse assembly, Jacobi-preconditioned CG, and VTK .vtu export.',
          },
          {
            icon: <Layers className="h-4 w-4 text-[var(--accent-primary)]" />,
            title: 'Nonlinear, Modal & Contact',
            text: 'Total Lagrangian Newton-Raphson, consistent-mass subspace iteration, and active-set penalty contact.',
          },
        ].map((cap) => (
          <div
            key={cap.title}
            className="rounded-xl border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-4"
          >
            <div className="flex items-center gap-2 text-xs font-semibold text-[var(--text-primary)]">
              {cap.icon}
              <span>{cap.title}</span>
            </div>
            <p className="mt-2 text-xs leading-relaxed text-[var(--text-secondary)]">{cap.text}</p>
          </div>
        ))}
      </section>

      {/* Curated Case Explorer */}
      <section className="space-y-4">
        <div className="flex items-end justify-between border-b border-[var(--border-hairline)] pb-3">
          <div>
            <h2 className="text-lg font-semibold tracking-tight text-[var(--text-primary)]">
              Curated Engineering Case Studies
            </h2>
            <p className="text-xs text-[var(--text-secondary)]">
              Every study pairs an interactive Three.js 2D/3D viewport with analytical validation and solver telemetry.
            </p>
          </div>
          <span className="hidden sm:inline font-mono text-xs text-[var(--text-muted)]">8 Report Modules</span>
        </div>

        <div className="grid grid-cols-1 gap-4 md:grid-cols-2">
          {CASE_CARDS.map((card) => (
            <Link
              key={card.path}
              to={card.path}
              className="group flex flex-col justify-between rounded-xl border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-5 transition hover:border-[var(--accent-primary)]/50 active:scale-[0.99]"
            >
              <div className="space-y-2">
                <div className="flex items-center justify-between gap-2">
                  <span className="rounded border border-[var(--border-hairline)] bg-[var(--bg-subtle)]/60 px-2 py-0.5 font-mono text-[11px] text-[var(--text-secondary)]">
                    {card.badge}
                  </span>
                  <span className="font-mono text-[11px] font-medium text-[var(--accent-primary)]">
                    {card.metric}
                  </span>
                </div>
                <h3 className="text-base font-semibold tracking-tight text-[var(--text-primary)] group-hover:text-[var(--accent-primary)]">
                  {card.title}
                </h3>
                <p className="text-xs leading-relaxed text-[var(--text-secondary)]">{card.desc}</p>
              </div>
              <div className="mt-4 flex items-center gap-1 text-xs font-medium text-[var(--accent-primary)]">
                <span>Open report &amp; viewport</span>
                <ArrowRight className="h-3.5 w-3.5 transition-transform group-hover:translate-x-0.5" />
              </div>
            </Link>
          ))}
        </div>
      </section>
    </div>
  );
};
