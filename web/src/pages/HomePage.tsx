import React from 'react';
import { Link } from 'react-router-dom';
import { ArrowRight, Github } from 'lucide-react';
import { FeaViewport } from '../components/FeaViewport';
import { SolverPipelineDiagram } from '../components/SolverPipelineDiagram';
import {
  BooktabsTable,
  MarginNote,
  MonographChapter,
  ReportSection,
  ReportSubsection,
  WideBand,
} from '../components/ReportPrimitives';
import { CASE_STUDY_ITEMS, VALIDATION_ITEMS } from '../lib/navItems';
import { SITE_LINKS } from '../lib/siteLinks';
import {
  PRODUCT_ANALYSIS_FAMILIES,
  PRODUCT_EXIT_CODES,
  PRODUCT_MANDATORY_CHECKS,
  PRODUCT_VV_BENCHMARKS,
} from '../lib/solverFacts';

const PAGE_SECTIONS = [
  { id: 'solver-what', label: '0.1 Product' },
  { id: 'solver-capabilities', label: '0.2 Capabilities' },
  { id: 'solver-architecture', label: '0.3 Architecture' },
  { id: 'solver-verification', label: '0.4 Verification' },
  { id: 'solver-ecosystem', label: '0.5 Ecosystem and MCP' },
  { id: 'solver-scope', label: '0.6 Scope and provenance' },
  { id: 'solver-explore', label: '0.7 Explore' },
];

const SectionJumpNav: React.FC = () => (
  <nav
    aria-label="Solver guide sections"
    className="mx-auto max-w-[74ch] border-y border-[var(--rule-hairline)] py-3"
  >
    <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
      On this page
    </div>
    <div className="mt-2 flex flex-wrap gap-x-4 gap-y-1.5">
      {PAGE_SECTIONS.map((section) => (
        <button
          key={section.id}
          type="button"
          onClick={() =>
            document.getElementById(section.id)?.scrollIntoView({ behavior: 'smooth', block: 'start' })
          }
          className="font-mono text-[11px] text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
        >
          {section.label}
        </button>
      ))}
    </div>
  </nav>
);

const primaryButtonClass =
  'inline-flex items-center gap-2 rounded-[2px] border border-[var(--rule-strong)] bg-[var(--ink-primary)] px-3 py-1.5 font-sans-ui text-xs font-medium text-[var(--bg-canvas)] transition hover:border-[var(--accent-blueprint)] hover:bg-[var(--accent-blueprint)] active:translate-y-px';

const secondaryButtonClass =
  'inline-flex items-center gap-1.5 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-3 py-1.5 font-sans-ui text-xs font-medium text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)] active:translate-y-px';

export const HomePage: React.FC = () => {
  return (
    <MonographChapter
      chapterLabel="Solver Product Guide · Current Product Main"
      title="CrucibleFEA: Agent-First C++20 Finite Element Solver"
      lead="CrucibleFEA is a deterministic, fail-closed finite element solver for structural, thermal, thermoelastic, buckling, plasticity, and contact mechanics, with built-in verification and one-way FSI/CHT coupling. It runs as a 2.0 MB release binary built for solo engineers, hardware startups, and AI coding agents."
    >
      <div className="mx-auto max-w-[74ch] space-y-3">
        <div className="flex flex-wrap items-center gap-2.5">
          <a
            href={SITE_LINKS.productRepo}
            target="_blank"
            rel="noreferrer"
            className={primaryButtonClass}
          >
            <Github className="h-3.5 w-3.5" />
            <span>Solver Repository</span>
          </a>
          <Link to="/case-studies" className={secondaryButtonClass}>
            <span>Case Studies</span>
            <ArrowRight className="h-3 w-3" />
          </Link>
          <Link to="/validation" className={secondaryButtonClass}>
            <span>Validation Evidence</span>
            <ArrowRight className="h-3 w-3" />
          </Link>
        </div>
        <p className="font-mono text-[11px] leading-relaxed text-[var(--ink-muted)]">
          Product reference: {SITE_LINKS.productReferenceLabel}. Study solver pin in this repository:{' '}
          {SITE_LINKS.solverTagPinned}.
        </p>
      </div>

      <WideBand>
        <FeaViewport
          datasetFile="lug_bracket.json"
          figureNumber="Figure 0.1"
          caption="Interactive 3D view of an aircraft aluminum bracket under a 15 kN pull, generated with the pinned v1.0.0 solver. Drag to rotate, scroll to zoom, hover over any spot to read the stress, or slice through the part with the Z-clip slider."
          heightClass="h-[440px] sm:h-[500px]"
          defaultField="von_mises"
          defaultColormap="turbo"
          heroMode
        />
      </WideBand>

      <SectionJumpNav />

      <ReportSection id="solver-what" number="0.1" title="What CrucibleFEA Is">
        <MarginNote label="Product Main Snapshot">
          2.0 MB release binary, 147 Google Tests plus the C ABI smoke test, seven stable analysis
          families, and fail-closed exit code 8. Study solver pin: {SITE_LINKS.solverTagPinned}.
        </MarginNote>
        <p>
          Before aerospace, space, or robotics teams machine physical hardware, they simulate it. Finite
          element analysis slices a CAD part into elements, solves equilibrium, heat transfer, or vibration
          equations across the mesh, and maps stress, temperature, or mode shapes back onto the part.
          Commercial tools often hide that chain behind a black box. CrucibleFEA implements the pipeline
          from scratch in C++20.
        </p>
        <p>
          The product is built for solo engineers, hardware startups, and AI coding agents. Every job
          follows a deterministic gate: validate the mesh and job, create a plan with a resource estimate
          and plan hash, run with that exact plan approved, then render a report. Compact JSON goes to
          stdout while detailed logs stay on disk. Mandatory physics checks fail closed with exit code 8
          instead of issuing an unverified claim.
        </p>
        <p>
          Two repositories split the work. The standalone product repository owns the solver kernel, CLI,
          JSON job contract, schemas, verification suite, reports, plots, MCP wrapper, and product docs.
          This repository owns the CAD models, 40 study and benchmark drivers, generated results,
          publication scripts, and this website, and it consumes a pinned solver release (
          {SITE_LINKS.solverTagPinned}) through CMake FetchContent. The explanation below describes the
          current product README on main; the case studies and study benchmark chapters were generated
          with the pinned {SITE_LINKS.solverTagPinned} solver and are labeled as such.
        </p>
      </ReportSection>

      <ReportSection id="solver-capabilities" number="0.2" title="Capabilities and Analysis Families">
        <p>
          The product README describes seven stable analysis families. Each family is backed by
          solver-owned mandatory checks and built-in analytical verification benchmarks. The table links
          each family to the study pages that demonstrate it on real hardware.
        </p>
        <BooktabsTable
          wide
          tableNumber="Table 0.1"
          caption="Stable analysis families in the current product README, with evidence on this site."
          columns={[
            { key: 'family', header: 'Analysis Family' },
            { key: 'computes', header: 'What It Computes' },
            { key: 'useCase', header: 'Typical Engineering Use' },
            { key: 'evidence', header: 'Evidence' },
          ]}
          rows={PRODUCT_ANALYSIS_FAMILIES.map((family) => ({
            family: (
              <span className="font-medium text-[var(--ink-primary)]">{family.family}</span>
            ),
            computes: family.computes,
            useCase: family.useCase,
            evidence: family.evidencePath ? (
              <Link
                to={family.evidencePath}
                className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
              >
                {family.evidence}
              </Link>
            ) : (
              family.evidence
            ),
          }))}
        />
        <p>
          One-way FSI and conjugate heat transfer coupling extends the stack beyond the seven families:
          surface pressure, traction, temperature, and heat flux fields map from the CFD companion into a
          CrucibleFEA structural, thermal, or thermoelastic job through fsi-cht-exchange-v1. See Section
          0.5 for the companion toolchain. Product V&amp;V benchmarks exercise Q4 and T10 elements; the
          pinned {SITE_LINKS.solverTagPinned} study suite in this repository also exercises Q8 and H8
          elements.
        </p>
      </ReportSection>

      <ReportSection id="solver-architecture" number="0.3" title="How the Solver Works">
        <p>
          CrucibleFEA runs every simulation through one deterministic sequence: validate the mesh and job,
          compute a plan with budget estimates, assumptions, confirmations, and a plan hash, execute only
          when that exact plan is approved, and render self-contained HTML reports, PNG plots, result
          JSON, and a verification manifest. Repeating a run with unchanged inputs and the same approved
          plan returns the cached result without recomputing.
        </p>
        <p>
          The kernel is C++20. Assembly builds element stiffness, mass, conductivity, and thermal load
          terms; global sparse systems are solved with a sparse direct factorization or OpenMP parallel
          preconditioned conjugate gradients. The current README notes deterministic thread-ordered T10
          triplet assembly, O(1) amortized k-NN lookup in surface_exchange.hpp, and optional CHOLMOD and
          MUMPS direct backends. The Validation section walks through the equations, benchmark evidence,
          and solver scaling measurements from the pinned study suite.
        </p>
      </ReportSection>

      <WideBand>
        <SolverPipelineDiagram />
      </WideBand>

      <ReportSection id="solver-verification" number="0.4" title="Verification and Validation Summary">
        <p>
          Verification asks whether the equations are solved correctly. Product main enforces mandatory
          checks for {PRODUCT_MANDATORY_CHECKS.join(', ')}. Its built-in V&amp;V runner checks analytical
          benchmarks across all seven families, and the product README reports 147 Google Tests plus the
          crucible_c_abi_smoke test passing. Table 0.2 reproduces the product README benchmark summary.
        </p>
        <BooktabsTable
          wide
          tableNumber="Table 0.2"
          caption="Product verification benchmarks from the current README on main, with measured results and tolerances."
          columns={[
            { key: 'id', header: 'Benchmark ID', mono: true },
            { key: 'analysis', header: 'Analysis' },
            { key: 'metric', header: 'Metric', mono: true },
            { key: 'measured', header: 'Measured', align: 'right', mono: true },
            { key: 'tolerance', header: 'Tolerance', align: 'right', mono: true },
          ]}
          rows={PRODUCT_VV_BENCHMARKS.map((row) => ({
            id: row.id,
            analysis: row.analysis,
            metric: row.metric,
            measured: row.measured,
            tolerance: row.tolerance,
          }))}
        />
        <p>
          Validation asks whether the model represents the hardware. The case studies on this site are
          application validation, and the 20-benchmark scorecard and method chapters were generated with
          the pinned {SITE_LINKS.solverTagPinned} study drivers rather than product main. The{' '}
          <Link
            to="/validation"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            Validation landing
          </Link>{' '}
          explains that distinction and indexes all six study benchmark and method chapters; Chapter 18
          holds the complete scorecard, scaling data, and core equations.
        </p>
      </ReportSection>

      <ReportSection id="solver-ecosystem" number="0.5" title="Ecosystem, MCP and Integrations">
        <p>
          CrucibleFEA speaks the shared{' '}
          <a
            href={SITE_LINKS.productDocs.simContract}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            sim-contract-v2
          </a>{' '}
          CLI contract. Exit codes are part of that contract, which is what lets an engineer or an agent
          tell a successful verified run from a schema mistake or a failed physics check without parsing
          prose.
        </p>
        <BooktabsTable
          wide
          tableNumber="Table 0.3"
          caption="sim-contract-v2 exit codes from the current product README."
          columns={[
            { key: 'code', header: 'Code', mono: true },
            { key: 'meaning', header: 'Meaning', mono: true },
            { key: 'behavior', header: 'Behavior' },
          ]}
          rows={PRODUCT_EXIT_CODES.map((row) => ({
            code: row.code,
            meaning: row.meaning,
            behavior: row.behavior,
          }))}
        />
        <p>
          The product ships an MCP wrapper and agent documentation. The{' '}
          <a
            href={SITE_LINKS.productDocs.agentUsage}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            agent usage guide
          </a>{' '}
          and the{' '}
          <a
            href={SITE_LINKS.productDocs.skill}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            SKILL.md
          </a>{' '}
          reference cover the CLI and MCP surface. The current README reports a cold workflow at 17,712
          bytes against a 20,000 byte gate and a compact capabilities payload at 7,570 bytes.
        </p>
        <p>
          The companion toolchain keeps geometry, flow, and structure in separate repositories behind the
          same contract.{' '}
          <a
            href={SITE_LINKS.companionTools.anvilMesh}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            anvil-mesh
          </a>{' '}
          handles CAD-to-mesh conversion, and{' '}
          <a
            href={SITE_LINKS.companionTools.vortexCfd}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            vortex-cfd
          </a>{' '}
          handles CFD and conjugate heat transfer. Coupled runs pass wall pressure, traction, temperature,
          heat flux, and reference temperature through the{' '}
          <a
            href={SITE_LINKS.productDocs.fsiExchange}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            fsi-cht-exchange-v1
          </a>{' '}
          bundle, with a manifest and field hash checked before CrucibleFEA maps values onto the solid
          surface.
        </p>
      </ReportSection>

      <ReportSection id="solver-scope" number="0.6" title="Scope, Limitations and Provenance">
        <p>
          This page states supported scope from the current product README and this repository's
          documentation. It makes no roadmap or future capability commitments. The table records what is
          current product main, what is pinned in this study repository, and where the boundaries sit.
        </p>
        <BooktabsTable
          wide
          tableNumber="Table 0.4"
          caption="Verified scope and provenance boundaries for the solver explanation and study evidence."
          columns={[
            { key: 'topic', header: 'Topic' },
            { key: 'statement', header: 'Current Statement' },
          ]}
          rows={[
            {
              topic: 'Product reference',
              statement: `Current product README on main (${SITE_LINKS.productReferenceLabel}).`,
            },
            {
              topic: 'Study solver pin',
              statement: `Case studies, CAD, and study benchmark pages were generated with crucible-fea ${SITE_LINKS.solverTagPinned} through CMake FetchContent.`,
            },
            {
              topic: 'Stable analysis families',
              statement:
                'Static, modal, thermal, thermoelastic, buckling, plasticity, and contact, with one-way FSI and CHT coupling through fsi-cht-exchange-v1.',
            },
            {
              topic: 'Element coverage',
              statement:
                'Product V&V benchmarks exercise Q4 and T10 elements. The pinned study suite also exercises Q8 and H8 elements.',
            },
            {
              topic: 'Platform scope',
              statement: 'macOS Apple Silicon and Linux for source builds.',
            },
            {
              topic: 'Fail-closed contract',
              statement:
                'Mandatory physics checks gate verified claims. A failed check exits with code 8 and produces no plots or verified result.',
            },
            {
              topic: 'Repository split',
              statement:
                'crucible-fea owns the solver kernel, CLI, contract, tests, and product docs. FEA-studies owns CAD, drivers, generated results, publication scripts, and this website.',
            },
          ]}
        />
        <p>
          The study drivers link the crucible_fea target and do not copy solver headers into this
          repository. You can browse the 40 study and benchmark drivers, CAD models, and generated results
          in the{' '}
          <a
            href={SITE_LINKS.studiesRepo}
            target="_blank"
            rel="noreferrer"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            FEA-studies repository
          </a>
          .
        </p>
      </ReportSection>

      <ReportSection id="solver-explore" number="0.7" title="Explore Case Studies and Validation">
        <p>
          The site has two evidence sections. Case Studies shows the solver applied to aerospace, space,
          robotics, and motorsport hardware. Validation covers product V&amp;V benchmarks, study benchmark
          chapters, and the method pages behind them.
        </p>
        <ReportSubsection number="0.7.1" title="Case Studies">
          <BooktabsTable
            wide
            tableNumber="Table 0.5"
            caption="Twelve hardware case studies with domain and plain-English summaries."
            columns={[
              { key: 'ch', header: 'Chapter', mono: true },
              { key: 'study', header: 'Study' },
              { key: 'domain', header: 'Domain' },
              { key: 'scope', header: 'Plain-English Summary' },
            ]}
            rows={CASE_STUDY_ITEMS.map((item) => ({
              ch: item.chapter,
              study: (
                <Link
                  to={item.path}
                  className="font-serif-body text-sm font-semibold text-[var(--ink-primary)] underline-offset-2 hover:text-[var(--accent-blueprint)] hover:underline"
                >
                  {item.label}
                </Link>
              ),
              domain: item.domain ?? '',
              scope: item.summary,
            }))}
          />
          <div>
            <Link to="/case-studies" className={secondaryButtonClass}>
              <span>Open the Case Studies index</span>
              <ArrowRight className="h-3 w-3" />
            </Link>
          </div>
        </ReportSubsection>

        <ReportSubsection number="0.7.2" title="Validation & Verification">
          <BooktabsTable
            wide
            tableNumber="Table 0.6"
            caption="Six study benchmark and method chapters in the Validation section."
            columns={[
              { key: 'ch', header: 'Chapter', mono: true },
              { key: 'page', header: 'Page' },
              { key: 'scope', header: 'Plain-English Summary' },
            ]}
            rows={VALIDATION_ITEMS.map((item) => ({
              ch: item.chapter,
              page: (
                <Link
                  to={item.path}
                  className="font-serif-body text-sm font-semibold text-[var(--ink-primary)] underline-offset-2 hover:text-[var(--accent-blueprint)] hover:underline"
                >
                  {item.label}
                </Link>
              ),
              scope: item.summary,
            }))}
          />
          <div>
            <Link to="/validation" className={secondaryButtonClass}>
              <span>Open the Validation index</span>
              <ArrowRight className="h-3 w-3" />
            </Link>
          </div>
        </ReportSubsection>
      </ReportSection>
    </MonographChapter>
  );
};
